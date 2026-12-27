import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {orderMesh} from '../tools/csb_models/meshoptimizer_order.mjs';

const source = readFileSync(new URL('../src/csb/csb_v22_tripo_golem.inc', import.meta.url), 'utf8');
const vertices = source.match(/tripo_golem_vertices\[\] = \{([\s\S]*?)\n\};/)[1];
const triangles = source.match(/tripo_golem_faces\[\] = \{([\s\S]*?)\n\};/)[1];
const points = [...vertices.matchAll(/\{([^{}]+)\}/g)].map(
    m => m[1].split(',').map(v => Number(v.trim().replace(/f$/, ''))));
const faces = [...triangles.matchAll(/\{\{(\d+),\s*(\d+),\s*(\d+)\}\}/g)].map(
    m => m.slice(1).map(Number));
const result = await orderMesh(points, faces);
const original = new Map(points.map((p, i) => [p, i]));
const key = f => f.join(',');
function count(tris) {
    const counts = new Map();
    for (const f of tris) counts.set(key(f), (counts.get(key(f)) || 0) + 1);
    return counts;
}
assert.deepEqual(count(result.faces.map(f => f.map(i => original.get(result.points[i])))),
    count(faces));
assert.ok(result.acmr[1] < result.acmr[0]);
await assert.rejects(orderMesh(points, [[0, 1, points.length]]));
console.log('CSB Tripo Golem meshoptimizer', points.length, 'vertices', faces.length,
    'triangles, FIFO ACMR', result.acmr.map(v => v.toFixed(3)).join(' -> '));
