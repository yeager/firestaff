import assert from 'node:assert/strict';
import test from 'node:test';
import {Document, NodeIO} from '@gltf-transform/core';
import {EXTMeshoptCompression, KHRMeshQuantization} from '@gltf-transform/extensions';
import {MeshoptEncoder} from 'meshoptimizer';
import {prepare} from './prepare.mjs';

// A one-pixel synthetic RGB image, separate from any private texture.
const image = Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAIAAACQd1PeAAAADElEQVR4nGP4nyICAAPdAXifYkJGAAAAAElFTkSuQmCC', 'base64');

async function grid(compressed, tangent = null, shuffled = false) {
    const doc = new Document(), buffer = doc.createBuffer();
    const attribute = (type, array) => doc.createAccessor().setBuffer(buffer).setType(type).setArray(array);
    const xyz = [], normals = [], uvs = [], indices = [];
    for (let y = 0; y < 16; y++) {
        for (let x = 0; x < 16; x++) {
            xyz.push(x, y, (x + y) % 3 / 10);
            normals.push(0, 0, 127);
            uvs.push(x / 15, y / 15);
            const i = y * 16 + x;
            if (x < 15 && y < 15) indices.push(i, i + 1, i + 16, i + 16, i + 1, i + 17);
        }
    }
    if (shuffled) {
        const triangles = [];
        for (let i = 0; i < indices.length; i += 3) triangles.push(indices.slice(i, i + 3));
        const reordered = triangles.map((_, i) => triangles[(i * 137) % triangles.length]);
        indices.splice(0, indices.length, ...reordered.flat());
    }
    const texture = doc.createTexture().setImage(image).setMimeType('image/png');
    const material = doc.createMaterial().setBaseColorTexture(texture)
        .setMetallicRoughnessTexture(texture).setNormalTexture(texture)
        .setRoughnessFactor(0.7).setMetallicFactor(0.2);
    const primitive = doc.createPrimitive().setMaterial(material)
        .setAttribute('POSITION', attribute('VEC3', new Float32Array(xyz)))
        .setAttribute('NORMAL', attribute('VEC3', new Int8Array(normals)).setNormalized(true))
        .setAttribute('TEXCOORD_0', attribute('VEC2', new Float32Array(uvs)))
        .setIndices(attribute('SCALAR', new Uint16Array(indices)));
    if (tangent !== null) {
        const values = new Float32Array(xyz.length);
        values[0] = tangent;
        primitive.setAttribute('TANGENT', attribute('VEC3', values));
    }
    doc.createScene().addChild(doc.createNode().setMesh(doc.createMesh().addPrimitive(primitive)));
    const io = new NodeIO().registerExtensions([EXTMeshoptCompression, KHRMeshQuantization]);
    doc.createExtension(KHRMeshQuantization).setRequired(true);
    if (compressed) {
        await MeshoptEncoder.ready;
        doc.createExtension(EXTMeshoptCompression).setRequired(true);
        io.registerDependencies({'meshopt.encoder': MeshoptEncoder});
    }
    return io.writeBinary(doc);
}

for (const compressed of [false, true]) {
    test('preserve PBR and dequantize indexed grid, meshopt ' + compressed, async () => {
        const input = await grid(compressed);
        const {output, report} = await prepare(input, 100);
        assert.equal(report.inputTriangles, 450);
        assert.ok(report.triangles > 0 && report.triangles <= 100);
        assert.equal(report.outputSHA256, (await prepare(input, 100)).report.outputSHA256);
        const doc = await new NodeIO().readBinary(output);
        assert.equal(doc.getRoot().listExtensionsRequired().length, 0);
        const primitive = doc.getRoot().listMeshes()[0].listPrimitives()[0];
        assert.ok(primitive.getAttribute('NORMAL').getArray() instanceof Float32Array);
        assert.equal(primitive.getAttribute('NORMAL').getArray()[2], 1);
        assert.equal(primitive.getAttribute('TEXCOORD_0').getCount(), report.welded);
        const positions = primitive.getAttribute('POSITION').getArray();
        const uvs = primitive.getAttribute('TEXCOORD_0').getArray();
        for (let i = 0; i < positions.length / 3; i++) {
            assert.ok(Math.abs(uvs[2 * i] - positions[3 * i] / 15) < 1e-5);
            assert.ok(Math.abs(uvs[2 * i + 1] - positions[3 * i + 1] / 15) < 1e-5);
        }
        const material = primitive.getMaterial();
        assert.equal(material.getRoughnessFactor(), 0.7);
        assert.equal(material.getMetallicFactor(), 0.2);
        for (const texture of [material.getBaseColorTexture(), material.getNormalTexture(),
                               material.getMetallicRoughnessTexture()]) {
            assert.deepEqual(Buffer.from(texture.getImage()), image);
        }
    });
}

test('reject invalid inputs and impossible budgets', async () => {
    await assert.rejects(prepare(Buffer.alloc(100)), /GLB/);
    const source = await grid(true);
    await assert.rejects(prepare(source, 0), /budget/);
    await assert.rejects(prepare(source, 5462), /budget/);
});

test('optional GPU ordering preserves oriented triangles and all vertex streams', async () => {
    const input = await grid(false, null, true);
    const baseline = await prepare(input, 500, {gpuOrder: false});
    const optimized = await prepare(input, 500, {gpuOrder: true});
    assert.equal(baseline.report.gpuOrder, undefined);
    assert.ok(optimized.report.gpuOrder.missesAfter < optimized.report.gpuOrder.missesBefore);
    assert.equal(optimized.report.outputSHA256,
        (await prepare(input, 500, {gpuOrder: true})).report.outputSHA256);
    async function triangles(bytes) {
        const doc = await new NodeIO().readBinary(bytes);
        const p = doc.getRoot().listMeshes()[0].listPrimitives()[0];
        const semantics = p.listSemantics().sort();
        assert.equal(doc.getRoot().listAccessors().length, semantics.length + 1);
        const indices = p.getIndices().getArray();
        const streams = semantics.map(name => {
            const a = p.getAttribute(name);
            return {data: a.getArray(), width: a.getElementSize()};
        });
        const vertex = i => streams.map(({data, width}) =>
            Array.from(data.subarray(i * width, (i + 1) * width)));
        const faces = [];
        for (let i = 0; i < indices.length; i += 3)
            faces.push(JSON.stringify([vertex(indices[i]), vertex(indices[i + 1]), vertex(indices[i + 2])]));
        return {semantics, faces: faces.sort()};
    }
    assert.deepEqual(await triangles(optimized.output), await triangles(baseline.output));
    const reduced = await prepare(input, 100, {gpuOrder: true});
    assert.deepEqual(await triangles(reduced.output), await triangles((await prepare(input, 100, {gpuOrder: false})).output));
});

test('vertex ordering preserves every oriented triangle without reduction', async () => {
    const input = await grid(false);
    const source = await new NodeIO().registerExtensions([KHRMeshQuantization]).readBinary(input);
    const {output} = await prepare(input, 500);
    const result = await new NodeIO().readBinary(output);
    function triangles(document) {
        const primitive = document.getRoot().listMeshes()[0].listPrimitives()[0];
        const positions = primitive.getAttribute('POSITION').getArray();
        const indices = primitive.getIndices().getArray(), keys = [];
        for (let i = 0; i < indices.length; i += 3) {
            const corners = Array.from(indices.subarray(i, i + 3),
                index => Array.from(positions.subarray(index * 3, index * 3 + 3)).join(','));
            // Cyclic rotations preserve winding.
            keys.push([0, 1, 2].map(n => [...corners.slice(n), ...corners.slice(0, n)].join('|')).sort()[0]);
        }
        return keys.sort();
    }
    assert.deepEqual(triangles(result), triangles(source));
});

test('discard only empty malformed Tripo tangent placeholders', async () => {
    const {output} = await prepare(await grid(false, NaN), 100);
    const doc = await new NodeIO().readBinary(output);
    assert.equal(doc.getRoot().listMeshes()[0].listPrimitives()[0].getAttribute('TANGENT'), null);
    await assert.rejects(prepare(await grid(false, 1), 100), /tangent data/);
});

test('accept empty Tripo declarations but reject extension payloads', async () => {
    const glb = Buffer.from(await grid(false));
    const end = 20 + glb.readUInt32LE(12);
    const json = JSON.parse(glb.subarray(20, end));
    function modified() {
        const data = Buffer.from(JSON.stringify(json));
        const padded = Buffer.alloc(Math.ceil(data.length / 4) * 4, 32);
        data.copy(padded);
        const result = Buffer.concat([glb.subarray(0, 20), padded, glb.subarray(end)]);
        result.writeUInt32LE(result.length, 8);
        result.writeUInt32LE(padded.length, 12);
        return result;
    }
    json.extensionsUsed.push('FB_ngon_encoding', 'KHR_materials_volume');
    assert.ok((await prepare(modified(), 100)).report.triangles <= 100);
    json.materials[0].extensions = {KHR_materials_volume: {thicknessFactor: 0.1}};
    await assert.rejects(prepare(modified(), 100), /Unsupported extension/);
    json.extensionsRequired.push('FB_ngon_encoding');
    await assert.rejects(prepare(modified(), 100), /Unsupported required extension/);
});
