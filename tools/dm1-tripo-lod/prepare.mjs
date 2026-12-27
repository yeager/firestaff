// Offline prepass for static Tripo exports. The Python importer enforces the final ABI.
import {createHash} from 'node:crypto';
import {readFile, stat, writeFile} from 'node:fs/promises';
import {NodeIO} from '@gltf-transform/core';
import {EXTMeshoptCompression, KHRMeshQuantization} from '@gltf-transform/extensions';
import {compactPrimitive, dequantize, prune, weld} from '@gltf-transform/functions';
import {MeshoptDecoder, MeshoptEncoder, MeshoptSimplifier} from 'meshoptimizer';

const maxBytes = 256 * 1024 * 1024;
const supported = new Set(['KHR_mesh_quantization', 'EXT_meshopt_compression']);
const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');

function requireValue(ok, message) {
    if (!ok) throw new Error(message);
}

function preflight(bytes) {
    const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    requireValue(bytes.length >= 28 && bytes.length <= maxBytes &&
        view.getUint32(0, true) === 0x46546c67 && view.getUint32(4, true) === 2 &&
        view.getUint32(8, true) === bytes.length && view.getUint32(16, true) === 0x4e4f534a,
        'Expected a GLB 2.0 file of at most 256 MiB');
    const jsonEnd = 20 + view.getUint32(12, true);
    requireValue(jsonEnd + 8 <= bytes.length, 'Invalid JSON length');
    const gltf = JSON.parse(new TextDecoder().decode(bytes.subarray(20, jsonEnd)));
    // Some 4K Tripo files declare these without actually using them.
    // Accept only empty, optional declarations. Never drop extension payloads.
    const empty = ['KHR_materials_volume', 'FB_ngon_encoding'];
    function hasPayload(node, name) {
        if (!node || typeof node !== 'object') return false;
        if (node.extensions && Object.hasOwn(node.extensions, name)) return true;
        return Object.values(node).some(value => hasPayload(value, name));
    }
    for (const ext of gltf.extensionsRequired ?? []) {
        requireValue(supported.has(ext), 'Unsupported required extension ' + ext);
    }
    for (const ext of gltf.extensionsUsed ?? []) {
        if (empty.includes(ext) && !hasPayload(gltf, ext)) continue;
        requireValue(supported.has(ext), 'Unsupported extension ' + ext);
    }
    const resources = [...gltf.buffers, ...gltf.images ?? []];
    requireValue(resources.every(r => !('uri' in r)), 'Only embedded resources are supported');
    requireValue(gltf.buffers.reduce((n, b) => n + b.byteLength, 0) <= maxBytes,
        'Decoded buffers exceed 256 MiB');
    requireValue(!gltf.animations?.length && !gltf.skins?.length &&
        gltf.nodes.filter(n => n.mesh !== undefined).length === 1 &&
        gltf.meshes.length === 1 && gltf.meshes[0].primitives.length === 1,
        'Expected a single static mesh, primitive and instance');
    const prim = gltf.meshes[0].primitives[0];
    requireValue(!prim.targets?.length && (prim.mode ?? 4) === 4 && prim.indices !== undefined,
        'Expected indexed triangles without morph targets');
    requireValue(gltf.accessors[prim.attributes.POSITION].count <= 4000000 &&
        gltf.accessors[prim.indices].count <= 18000000, 'Mesh exceeds offline conversion limits');
}

function reduce(primitive, budget) {
    const positions = primitive.getAttribute('POSITION').getArray();
    const indices = new Uint32Array(primitive.getIndices().getArray());
    requireValue(indices.length % 3 === 0 && indices.every(i => i < positions.length / 3),
        'Invalid triangle indices');
    if (indices.length <= budget * 3) return;
    // Large Tripo atlases split many positions. Permit seam collapses while
    // including shading and atlas coordinates in the simplifier's error metric.
    const attributes = ['NORMAL', 'TEXCOORD_0', 'COLOR_0']
        .map(name => primitive.getAttribute(name)).filter(Boolean);
    const stride = attributes.reduce((n, a) => n + a.getElementSize(), 0);
    const values = new Float32Array(positions.length / 3 * stride);
    let offset = 0;
    for (const attribute of attributes) {
        const data = attribute.getArray(), width = attribute.getElementSize();
        requireValue(attribute.getCount() === positions.length / 3, 'Mismatched attribute counts');
        for (let i = 0; i < attribute.getCount(); i++) {
            for (let j = 0; j < width; j++) values[i * stride + offset + j] = data[i * width + j];
        }
        offset += width;
    }
    const flags = ['Permissive', 'Prune'];
    const [triangles] = stride
        ? MeshoptSimplifier.simplifyWithAttributes(indices, positions, 3, values, stride,
            Array(stride).fill(0.1), null, 3 * budget, 1, flags)
        : MeshoptSimplifier.simplify(indices, positions, 3, 3 * budget, 1, flags);
    requireValue(triangles.length > 0 && triangles.length <= budget * 3,
        'Could not meet triangle target');
    primitive.getIndices().setArray(triangles);
    compactPrimitive(primitive);
}

// A small LRU simulation is a diagnostic, not a GPU performance measurement.
function cacheMisses(indices, size = 16) {
    const cache = [];
    let misses = 0;
    for (const index of indices) {
        const hit = cache.indexOf(index);
        if (hit < 0) misses++;
        else cache.splice(hit, 1);
        cache.unshift(index);
        if (cache.length > size) cache.pop();
    }
    return misses;
}

function orderForGpu(primitive) {
    const original = new Uint32Array(primitive.getIndices().getArray());
    const indices = original.slice();
    const before = cacheMisses(indices);
    // reorderMesh mutates indices and returns an old-to-new vertex map.
    const [remap, count] = MeshoptEncoder.reorderMesh(indices, true, false);
    for (const semantic of primitive.listSemantics()) {
        const old = primitive.getAttribute(semantic);
        const data = old.getArray(), width = old.getElementSize();
        requireValue(remap.length <= old.getCount(), 'Invalid vertex remap');
        const reordered = new data.constructor(count * width);
        for (let i = 0; i < remap.length; i++) {
            if (remap[i] === 0xffffffff) continue;
            requireValue(remap[i] < count, 'Invalid vertex destination');
            reordered.set(data.subarray(i * width, (i + 1) * width), remap[i] * width);
        }
        // Clone the accessor so shared streams cannot be modified twice.
        primitive.setAttribute(semantic, old.clone().setArray(reordered));
    }
    const indexAccessor = primitive.getIndices().clone();
    indexAccessor.setArray(count <= 65535 ? new Uint16Array(indices) : indices);
    primitive.setIndices(indexAccessor);
    return {cacheSize: 16, missesBefore: before, missesAfter: cacheMisses(indices)};
}

export async function prepare(bytes, budget = 5000, {gpuOrder = true} = {}) {
    requireValue(Number.isInteger(budget) && budget >= 1 && budget <= 5461,
        'Triangle budget must be 1..5461');
    preflight(bytes);
    await Promise.all([MeshoptDecoder.ready, MeshoptSimplifier.ready,
        ...(gpuOrder ? [MeshoptEncoder.ready] : [])]);
    const io = new NodeIO().registerExtensions([EXTMeshoptCompression, KHRMeshQuantization])
        .registerDependencies({'meshopt.decoder': MeshoptDecoder});
    const document = await io.readBinary(bytes);
    document.disposeExtension('EXT_meshopt_compression');
    const primitive = document.getRoot().listMeshes()[0].listPrimitives()[0];
    // A tangent must be VEC4. Some static Tripo exports supply a zero/NaN
    // VEC3 placeholder instead. Drop that empty stream and retain valid data.
    const tangents = primitive.getAttribute('TANGENT');
    if (tangents && tangents.getType() !== 'VEC4') {
        requireValue(tangents.getType() === 'VEC3' && tangents.getArray().every(v => v === 0 || Number.isNaN(v)),
            'Unsupported tangent data');
        primitive.setAttribute('TANGENT', null);
    }
    const inputTriangles = primitive.getIndices().getCount() / 3;
    await document.transform(dequantize(), weld());
    reduce(primitive, budget);
    await document.transform(prune({keepAttributes: true, keepIndices: true, keepSolidTextures: true}));
    const gpuOrderReport = gpuOrder ? orderForGpu(primitive) : null;
    // Cloned accessors replace the original streams. Remove the unused copies
    // before writing the GLB so the optional pass does not inflate the file.
    if (gpuOrderReport)
        await document.transform(prune({keepAttributes: true, keepIndices: true, keepSolidTextures: true}));
    const positions = primitive.getAttribute('POSITION').getArray();
    const remap = MeshoptSimplifier.generatePositionRemap(positions, 3);
    const welded = new Set(remap).size;
    requireValue(welded <= 4096, 'Too many welded positions, reduce the triangle budget');
    const output = await io.writeBinary(document);
    const report = {
        sourceSHA256: sha256(bytes), outputSHA256: sha256(output), inputTriangles,
        triangles: primitive.getIndices().getCount() / 3, welded,
        materials: document.getRoot().listMaterials().length,
        textures: document.getRoot().listTextures().length,
    };
    if (gpuOrderReport) report.gpuOrder = gpuOrderReport;
    return {output, report};
}

async function main() {
    const args = process.argv.slice(2);
    const enableOrder = args.includes('--gpu-order');
    const disableOrder = args.includes('--no-gpu-order');
    const gpuOrder = !disableOrder;
    const positional = args.filter(arg => arg !== '--gpu-order' && arg !== '--no-gpu-order');
    const [source, dest, target = '5000', extra] = positional;
    requireValue(source && dest && !extra && !(enableOrder && disableOrder) &&
        args.length === positional.length + Number(enableOrder) + Number(disableOrder),
        'Usage: node prepare.mjs input.glb output.glb [triangles] [--no-gpu-order]');
    requireValue((await stat(source)).size <= maxBytes, 'Input exceeds 256 MiB');
    const {output, report} = await prepare(await readFile(source), Number(target), {gpuOrder});
    await writeFile(dest, output, {flag: 'wx'});
    console.log(JSON.stringify(report, null, 2));
}

if (import.meta.main) main().catch(error => {
    console.error(error.message);
    process.exitCode = 1;
});
