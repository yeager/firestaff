"""Compare a retail face's decoded source spans with a captured VDP1 draw."""
import ctypes


class DecodeReceipt(ctypes.Structure):
    _fields_ = [("image_id", ctypes.c_int), ("encoding", ctypes.c_uint16),
                ("width", ctypes.c_uint16), ("height", ctypes.c_uint16),
                ("image_offset", ctypes.c_uint32), ("image_bytes", ctypes.c_uint32),
                ("palette_offset", ctypes.c_uint32)] + [(name, ctypes.c_int) for name in
                ("indexed4", "palette_entries", "source_verified", "decoded",
                 "palette_decoded", "direct_color_555")]


class FaceTextureReceipt(ctypes.Structure):
    _fields_ = [("source_hash_verified", ctypes.c_int), ("texture", DecodeReceipt)]


class FaceTextureVerifier:
    def __init__(self, library, dgn, vram, face_type):
        self.lib = ctypes.CDLL(str(library.resolve()))
        self.fn = self.lib.nexus_v1_scene_face_texture
        self.fn.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int,
                            ctypes.POINTER(face_type), ctypes.c_void_p, ctypes.c_int,
                            ctypes.POINTER(ctypes.c_uint16), ctypes.c_int,
                            ctypes.POINTER(FaceTextureReceipt)]
        self.dgn, self.vram = dgn, vram
        self.base = int.from_bytes(dgn[0x14:0x16], "big") * 0x800
        self.pixels = (ctypes.c_uint8 * (4 * 1024 * 1024))()
        self.palette = (ctypes.c_uint16 * 16)()

    def compare(self, face, words):
        receipt = FaceTextureReceipt()
        if not self.fn(self.dgn, len(self.dgn), 1, ctypes.byref(face), self.pixels,
                       len(self.pixels), self.palette, 16, ctypes.byref(receipt)):
            return "unsupported", None
        tex = receipt.texture
        if not receipt.source_hash_verified or not tex.decoded:
            raise ValueError("Missing source receipt")
        mode = (words[1] >> 3) & 7
        width, height = ((words[4] >> 8) & 0x3f) * 8, words[4] & 0xff
        if (width, height) != (tex.width, tex.height) or (
                (mode, tex.encoding) not in ((1, 0x0008), (5, 0x0028))):
            return "format_mismatch", None
        start = self.base + tex.image_offset
        source = self.dgn[start:start+tex.image_bytes]
        offset = words[3] << 3
        captured = self.vram[offset:offset+tex.image_bytes]
        if len(source) != tex.image_bytes or len(captured) != tex.image_bytes:
            raise ValueError("Texture span outside source or VDP1 VRAM")
        # Ymir's raw VRAM dump uses the same bus byte order as the DGN.
        image_match = captured == source
        palette_match = None
        if tex.indexed4 and (words[1] >> 3) & 7 == 1:
            offset = (words[2] & ~3) << 3
            source_palette = b"".join(int(v).to_bytes(2, "big") for v in self.palette)
            palette_match = self.vram[offset:offset+32] == source_palette
        return "match" if image_match else "different", palette_match
