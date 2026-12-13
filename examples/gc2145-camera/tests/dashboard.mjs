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
const timers = new Map();
const calls = [];
let respond;
const jpeg = Uint8Array.of(255, 216, 255, 217);
const page = {
  AbortController, Blob, TextDecoder, URL,
  document: {getElementById: id => fields[id]},
  Image: class { async decode() {} },
  setTimeout(fn, ms) { timers.set(fn, ms); return fn; },
  clearTimeout(fn) { timers.delete(fn); },
  fetch(path, options) {
    calls.push([path, options.method]);
    return respond(options.signal);
  }
};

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
await advance(100);
assert.deepEqual(calls.at(-1), ['/frame', 'GET']);
assert.equal(fields.features.textContent.split(', ').length, 768);
assert.match(fields.features.textContent, /1\.2500$/);
assert.equal(fields.crop.hidden, false);

vector.setFloat32(0, NaN, true);
await advance(100);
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
await advance(100);
assert.deepEqual(calls.at(-1), ['/capture.jpg', 'GET']);
assert.equal(fields.camera.hidden, false);
URL.revokeObjectURL(fields.camera.src);
console.log('PASS dashboard timeout, retry, paired features, invalid data and sensor test');
