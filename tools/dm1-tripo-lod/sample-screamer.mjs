// The G603 single-view export has nearly five million triangles. Decode
// only its position and UV streams, one at a time, for the Bob transfer.
import {MeshoptDecoder} from 'meshoptimizer';
import {readFileSync} from 'node:fs';
import {createHash} from 'node:crypto';

const bytes = readFileSync(0);
if (createHash('sha256').update(bytes).digest('hex') !==
    '6ef3234a7532627b946b01c589796c2409dfb56be4f219b824b950bfdfe75b72') {
    throw new Error('Expected the reviewed G603 Screamer GLB');
}
const size = bytes.readUInt32LE(12);
const doc = JSON.parse(bytes.subarray(20, 20 + size));
await MeshoptDecoder.ready;
const step = 29;
for (const attribute of ['POSITION', 'TEXCOORD_0']) {
    const accessor = doc.accessors[doc.meshes[0].primitives[0].attributes[attribute]];
    const {byteStride, count, byteOffset, byteLength, mode, filter} =
        doc.bufferViews[accessor.bufferView].extensions.EXT_meshopt_compression;
    const start = size + 28 + byteOffset;
    const data = new Uint8Array(count * byteStride);
    MeshoptDecoder.decodeGltfBuffer(data, count, byteStride,
        bytes.subarray(start, start + byteLength), mode, filter);
    const samples = new Uint8Array(Math.ceil(count / step) * byteStride);
    for (let i = 0; i < count; i += step) {
        samples.set(data.subarray(i * byteStride, (i + 1) * byteStride), i / step * byteStride);
    }
    process.stdout.write(samples);
}
