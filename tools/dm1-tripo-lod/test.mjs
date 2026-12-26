import assert from 'node:assert/strict';
import test from 'node:test';
import {Document, NodeIO} from '@gltf-transform/core';
import {EXTMeshoptCompression, KHRMeshQuantization} from '@gltf-transform/extensions';
import {MeshoptEncoder} from 'meshoptimizer';
import {prepare} from './prepare.mjs';

// A one-pixel synthetic RGB image, separate from any private texture.
const image = Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAIAAACQd1PeAAAADElEQVR4nGP4nyICAAPdAXifYkJGAAAAAElFTkSuQmCC', 'base64');

async function grid(compressed) {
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
    const texture = doc.createTexture().setImage(image).setMimeType('image/png');
    const material = doc.createMaterial().setBaseColorTexture(texture)
        .setMetallicRoughnessTexture(texture).setNormalTexture(texture)
        .setRoughnessFactor(0.7).setMetallicFactor(0.2);
    const primitive = doc.createPrimitive().setMaterial(material)
        .setAttribute('POSITION', attribute('VEC3', new Float32Array(xyz)))
        .setAttribute('NORMAL', attribute('VEC3', new Int8Array(normals)).setNormalized(true))
        .setAttribute('TEXCOORD_0', attribute('VEC2', new Float32Array(uvs)))
        .setIndices(attribute('SCALAR', new Uint16Array(indices)));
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
