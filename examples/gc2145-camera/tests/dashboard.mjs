// Exercise the embedded page with a simulated camera and manual timers.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {setImmediate as settle} from 'node:timers/promises';
import {runInNewContext} from 'node:vm';

const html = readFileSync(new URL('../main/index.html', import.meta.url), 'utf8');
const fields = {};
for (const [, id] of html.matchAll(/id="([^"]+)"/g)) {
  fields[id] = {textContent: '', open: false};
}
fields.threshold.value = '70';
fields.boxes.replaceChildren = (...boxes) => { fields.boxes.children = boxes; };
const timers = new Map();
const calls = [];
let respond;
const jpeg = Uint8Array.of(255, 216, 255, 217);
const page = {
  AbortController, Blob, TextDecoder, URL, performance:{now:()=>100},
  document: {
    getElementById: id => fields[id],
    createElement: () => ({style: {}, append(label) { this.label = label; }})
  },
  Image: class { async decode() {} },
  setTimeout(fn, ms) { timers.set(fn, ms); return fn; },
  clearTimeout(fn) { timers.delete(fn); },
  fetch(path, options) {
    calls.push([path, options.method]);
    return respond(options.signal);
  }
};

const canvas = {drawImage(){},getImageData(){return {data:new Uint8Array(76800)}},
  clearRect(){},beginPath(){},lineTo(){},stroke(){},strokeRect(){}};
fields.trace.getContext = fields.camera.getContext = () => canvas;
fields.chip.style = {};
fields.history.replaceChildren = () => {};
const storage = new Map();
Object.assign(page,{window:{},location:{pathname:'/'},
  localStorage:{getItem:k=>storage.get(k),setItem:(k,v)=>storage.set(k,v)}});
async function advance(ms) {
  assert.deepEqual([...timers.values()], [ms]);
  const [fn] = timers.keys();
  timers.delete(fn);
  fn();
  await settle();
}

// Headers arrived, but the body never finishes. The deadline must cover both.
respond = signal => ({
  ok: true,
  arrayBuffer: () => new Promise((resolve, reject) => {
    signal.addEventListener('abort', () => reject(signal.reason));
  })
});
runInNewContext(html.match(/<script>([\s\S]*?)<\/script>/)[1], page);
await settle();
await advance(8000);
assert.match(fields.status.textContent, /timed out/);
assert.equal(fields.camera.hidden, true);

respond = () => new Response(jpeg, {headers: {'X-Frame-State': 'scene'}});
await advance(1000);
assert.equal(fields.status.textContent, 'Live camera');
assert.equal(fields.camera.hidden, false);

fields.model.open = true;
fields.model.ontoggle();
const packet = new Uint8Array(768 * 4 + jpeg.length);
packet.set(jpeg, 768 * 4);
const vector = new DataView(packet.buffer);
vector.setFloat32(767 * 4, 1.25, true);
respond = () => new Response(packet);
await advance(40);
assert.deepEqual(calls.at(-1), ['/frame', 'GET']);
assert.equal(fields.features.textContent.split(', ').length, 768);
assert.match(fields.features.textContent, /1\.2500$/);
assert.equal(fields.crop.hidden, false);

vector.setFloat32(0, NaN, true);
await advance(40);
assert.match(fields.status.textContent, /Invalid feature/);
assert.equal(fields.features.textContent, '');
assert.equal(fields.crop.hidden, true);
respond = () => new Response(packet.slice(0, -1));
await advance(1000);
assert.match(fields.status.textContent, /Incomplete camera JPEG/);

// A test clicked mid-preview must wait its turn and return to polling.
let finishPreview;
respond = () => new Promise(resolve => { finishPreview = resolve; });
await advance(1000);
fields.test.onclick();
assert.equal(fields.test.disabled, true);
assert.deepEqual(calls.at(-1), ['/frame', 'GET']);
finishPreview(new Response('Camera busy', {status: 503}));
await settle();
respond = () => new Response('Test complete');
await advance(0);
assert.deepEqual(calls.at(-1), ['/sensor-test', 'POST']);
assert.equal(fields.report.textContent, 'Test complete');
assert.equal(fields.test.disabled, false);
fields.model.open = false;
respond = () => new Response(jpeg);
await advance(40);
assert.deepEqual(calls.at(-1), ['/capture.jpg', 'GET']);
assert.equal(fields.camera.hidden, false);
// The rightmost detection is outside the Sprout centre crop.
fields.detect.checked = true;
fields.detect.onchange();
respond = () => new Response(jpeg, {headers: {
  'X-People': '[[120,12,159,119,87]]',
  'Server-Timing': 'capture;dur=2, process;dur=130, model;dur=112'
}});
await advance(40);
assert.deepEqual(calls.at(-1), ['/people.jpg?threshold=70', 'GET']);
assert.equal(fields.boxes.children[0].style.left, '75%');
assert.equal(fields.boxes.children[0].style.width, '25%');
assert.equal(fields.boxes.children[0].label.textContent, 'Person 87%');
assert.match(fields.metrics.textContent, /112 ms/);

respond = () => new Promise(resolve => { finishPreview = resolve; });
await advance(40);
fields.threshold.value = '85';
fields.threshold.oninput();
finishPreview(new Response(jpeg, {headers: {'X-People': '[[0,0,159,119,71]]'}}));
await settle();
assert.equal(fields.boxes.children.length, 0);

respond = () => new Response(jpeg, {headers: {'X-People': '[]'}});
await advance(40);
assert.deepEqual(calls.at(-1), ['/people.jpg?threshold=85', 'GET']);
assert.match(fields.count.textContent, /0$/);
respond = () => new Response(jpeg, {headers: {'X-People': '[[0,0,160,120,95]]'}});
await advance(40);
assert.match(fields.status.textContent, /Invalid person coordinates/);
assert.equal(fields.boxes.children.length, 0);
assert.equal(fields.camera.hidden, true);

console.log('PASS dashboard timeout, retry, paired features, invalid data, sensor test, detection boxes and stale responses');

const run = code => runInNewContext(code,page);
run(`
  function synthetic(x) {
    const data = new Uint8Array(160*120*4);
    for(let i=-5;i<=5;i++) for(let j=-5;j<=5;j++)
      data[((60+j)*160+x+i)*4]=255;
    return data;
  }
  const tracked = {x:60,y:60,template:patch(synthetic(60),60,60),path:[],missed:0};
  follow(synthetic(72),tracked);
`);
assert.equal(run('tracked.x'),72);
assert.equal(run('tracked.path.length'),1);
run('follow(new Uint8Array(76800),tracked)');
assert.equal(run('tracked.missed'),1);
assert.equal(run('classify([255,0,0])'),'Red');
run("frozen=[255,0,0]; el('name').value='Scarlet'; el('lesson').onsubmit({preventDefault(){}}); examples=[]; loadExamples()");
assert.equal(run('classify([252,3,1])'),'Scarlet');
assert.equal(run('classify([0,0,255])'),'Blue');
console.log('PASS target displacement, loss, colour correction, storage reload');

assert.equal(run('textured(patch(new Uint8Array(76800),60,60))'),false);
assert.equal(run('textured(tracked.template)'),true);
run('follow(synthetic(82),tracked)');
assert.equal(run('tracked.x'),82);
assert.equal(run('tracked.path.length'),1);
run(`
  const twins=synthetic(82);
  const other=synthetic(98);
  for(let i=0;i<twins.length;i++) twins[i]|=other[i];
  follow(twins,tracked);
`);
assert.equal(run('tracked.missed'),1);
run('for(let i=0;i<14;i++) follow(new Uint8Array(76800),tracked); follow(synthetic(82),tracked)');
assert.equal(run('tracked.missed'),12);
assert.equal(run("mergeLessons({format:'sprout-v2',rows:[['Other',255,0,0],['Mint',10,255,90]]})[0][0]"),'Scarlet');
assert.equal(run("mergeLessons({format:'sprout-v2',rows:[['Mint',10,255,90]]}).length"),2);
assert.throws(()=>run("mergeLessons({format:'sprout-v2',rows:[['Mint',-1,255,90]]})"),/Invalid/);
assert.throws(()=>run("mergeLessons({format:'sprout-v2',rows:Array(129).fill(['A',0,0,0])})"),/Invalid/);
assert.equal(run('sample(synthetic(80),80,60).join()'),'255,0,0');
run("frozen=null; el('detect').checked=false");
respond = () => new Response(jpeg);
await advance(1000);
assert.match(fields.network.textContent,/192\.168\.4\.1/);
console.log('PASS low texture, reacquisition, ambiguity, loss cutoff, lesson validation and direct Wi-Fi');

assert.equal(run('frameDelay(0)'),40);
assert.equal(run('frameDelay(24)'),16);
assert.equal(run('frameDelay(92)'),0);
let closed=0;
page.createImageBitmap=async()=>({close(){closed++;}});
await advance(40);
assert.equal(closed,1);
respond=()=>new Response('Camera busy',{status:503});
await advance(40);
assert.equal(fields.camera.hidden,false);
assert.match(fields.status.textContent,/paused/);
const before=calls.length;
page.document.hidden=true;
await advance(1000);
await advance(500);
assert.equal(calls.length,before);
page.document.hidden=false;
page.document.onvisibilitychange();
respond=()=>new Response(jpeg);
await advance(0);
assert.equal(closed,2);
console.log('PASS adaptive pacing, bitmap cleanup, busy frame retention and tab resume');
