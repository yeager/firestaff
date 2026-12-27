// Optional offline CSB indexed mesh ordering. Read JSON on stdin and write
// JSON on stdout. The package is shared with the existing DM1 authoring tools.
import {createRequire} from 'node:module';
import {fileURLToPath} from 'node:url';
import {readFileSync} from 'node:fs';

const require = createRequire(new URL('../dm1-tripo-lod/package.json', import.meta.url));
const {MeshoptEncoder} = require(process.env.CSB_MESHOPT_MODULE || 'meshoptimizer');

function acmr(indices) {
    // Simulated 16-entry FIFO, not a hardware performance prediction.
    const cache = [];
    let misses = 0;
    for (const index of indices) {
        if (!cache.includes(index)) {
            ++misses;
            if (cache.length === 16) cache.shift();
            cache.push(index);
        }
    }
    return misses / (indices.length / 3);
}

export async function orderMesh(points, faces) {
    if (!Array.isArray(points) || !points.length || !Array.isArray(faces) ||
        !faces.length || faces.some(f => !Array.isArray(f) || f.length !== 3 ||
        f.some(i => !Number.isInteger(i) || i < 0 || i >= points.length)))
        throw new Error('Invalid indexed triangle mesh');
    await MeshoptEncoder.ready;
    const indices = Uint32Array.from(faces.flat());
    const before = acmr(indices);
    const [remap, count] = MeshoptEncoder.reorderMesh(indices, true, false);
    const ordered = Array(count);
    for (let i = 0; i < remap.length; ++i)
        if (remap[i] !== 0xffffffff) ordered[remap[i]] = points[i];
    const triangles = [];
    for (let i = 0; i < indices.length; i += 3)
        triangles.push(Array.from(indices.subarray(i, i + 3)));
    return {points: ordered, faces: triangles, acmr: [before, acmr(indices)]};
}

if (process.argv[1] && fileURLToPath(import.meta.url) === process.argv[1]) {
    const {points, faces} = JSON.parse(readFileSync(0, 'utf8'));
    process.stdout.write(JSON.stringify(await orderMesh(points, faces)));
}
