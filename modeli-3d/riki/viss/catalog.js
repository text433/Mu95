// catalog.js <glb folder> <out.png> <columns> <cell> <start of path>...: every .glb drawn by three.js on one sheet
// THREE=<unpacked npm package three>, NAMES=1 writes the names, UNUSED=1 adds what the game does not use
const { chromium } = require('playwright'), http = require('http'), fs = require('fs'), path = require('path');
const [dir, out, cols, cell, ...pre] = process.argv.slice(2);
const walk = d => fs.readdirSync(d, { withFileTypes: true }).flatMap(e => e.isDirectory() ? walk(d + '/' + e.name) : [d + '/' + e.name]);
const files = walk(dir).filter(f => f.endsWith('.glb')).map(f => path.relative(dir, f)).filter(f => pre.some(p => f.startsWith(p)) && (process.env.UNUSED || !/unused|_sueltos/.test(f))).sort();
const page = `<body style="margin:0;background:#2b2e35"><script type="importmap">{"imports":{"three":"/three/build/three.module.js"}}</script><script type="module">
import * as T from 'three'; import { GLTFLoader } from '/three/examples/jsm/loaders/GLTFLoader.js';
const files = ${JSON.stringify(files)}, cols = ${cols}, S = ${cell}, rows = Math.ceil(files.length / cols);
const r = new T.WebGLRenderer({ antialias: true, preserveDrawingBuffer: true }); r.setSize(S, S);
const o = document.createElement('canvas'); o.width = cols * S; o.height = rows * S; const c = o.getContext('2d'); c.fillStyle = '#2b2e35'; c.fillRect(0, 0, o.width, o.height); document.body.append(o);
const L = new GLTFLoader(), P = new URLSearchParams(location.search);
for (let i = 0; i < files.length; i++) {
  const s = new T.Scene(); s.background = new T.Color(0x2b2e35);
  s.add(new T.HemisphereLight(0xffffff, 0x777777, 2.6)); const d = new T.DirectionalLight(0xffffff, 2); d.position.set(2, 3, 4); s.add(d);
  try {
    const g = await L.loadAsync('/glb/' + files[i].split('/').map(encodeURIComponent).join('/'));
    const m = g.animations.length ? new T.AnimationMixer(g.scene) : null;
    if (m) { m.clipAction(g.animations[0]).play(); m.update(.2); }
    s.add(g.scene); s.updateMatrixWorld(true);
    const b = new T.Box3(); let n = 0;
    g.scene.traverse(x => { if (x.isMesh) { if (x.isSkinnedMesh) { x.skeleton.update(); x.computeBoundingBox(); x.frustumCulled = false; } b.expandByObject(x, true); n++; } });
    const z = b.getSize(new T.Vector3()), m0 = b.getCenter(new T.Vector3()), R = z.length() / 2 || 1;
    // flat things are looked at from their widest side
    const v = files[i].startsWith('item') || files[i].startsWith('set') ? (z.x <= z.y && z.x <= z.z ? [1, .25, .35] : z.y <= z.x && z.y <= z.z ? [.25, 1, .35] : [.35, .25, 1]) : [.6, .35, 1];
    const cam = new T.OrthographicCamera(-R, R, R, -R, .001, R * 10); cam.position.copy(m0).add(new T.Vector3(...v).normalize().multiplyScalar(R * 4)); cam.lookAt(m0);
    r.render(s, cam); c.drawImage(r.domElement, (i % cols) * S, Math.floor(i / cols) * S);
    if (!n || !isFinite(R) || R > 50) console.log('ODD', files[i], n, R);
    g.scene.traverse(x => { if (x.isMesh) { x.geometry.dispose(); for (const k of [].concat(x.material)) { k.map?.dispose(); k.emissiveMap?.dispose(); k.dispose(); } } });
  } catch (e) { console.log('BAD', files[i], e.message); }
  if (P.get('names')) { c.fillStyle = '#ddd'; c.font = '10px sans-serif'; c.fillText(files[i].split('/').pop().replace('.glb', ''), (i % cols) * S + 3, Math.floor(i / cols) * S + S - 4, S - 6); }
}
window.done = o.toDataURL('image/png');
</script>`;
(async () => {
  const s = http.createServer((q, r) => {
    const u = decodeURIComponent(q.url.split('?')[0]);
    if (u === '/') { r.writeHead(200, { 'content-type': 'text/html' }); return r.end(page); }
    const f = u.startsWith('/three/') ? process.env.THREE + '/' + u.slice(7) : dir + u.slice(4);
    if (!fs.existsSync(f)) { r.writeHead(404); return r.end(); }
    r.writeHead(200, { 'content-type': f.endsWith('.js') ? 'text/javascript' : 'model/gltf-binary' }); r.end(fs.readFileSync(f));
  }).listen(0);
  const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage(); p.on('console', m => { if (!/GPU stall|GL Driver/.test(m.text())) console.log(m.text().slice(0, 300)); }); p.on('pageerror', e => console.log('ERR', e.message));
  await p.goto('http://localhost:' + s.address().port + '/?names=' + (process.env.NAMES || '')); await p.waitForFunction(() => window.done, null, { timeout: 100000 });
  fs.writeFileSync(out, Buffer.from((await p.evaluate(() => window.done)).split(',')[1], 'base64')); console.log(files.length, 'models');
  await b.close(); s.close();
})().catch(e => { console.log(e.message); process.exit(1); });
