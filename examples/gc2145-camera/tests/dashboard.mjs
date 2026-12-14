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
  AbortController, Blob, TextDecoder, URL, performance,
  document: {
    hidden: false,
    addEventListener(name, fn) { this[name] = fn; },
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
await advance(2000);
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
// The rightmost detection is outside the Sprout centre crop.
fields.detect.checked = true;
fields.detect.onchange();
respond = () => new Response(jpeg, {headers: {
  'X-People': '[[120,12,159,119,87]]',
  'Server-Timing': 'capture;dur=2, process;dur=130, model;dur=112'
}});
await advance(100);
assert.deepEqual(calls.at(-1), ['/people.jpg?threshold=70', 'GET']);
assert.equal(fields.boxes.children[0].style.left, '75%');
assert.equal(fields.boxes.children[0].style.width, '25%');
assert.equal(fields.boxes.children[0].label.textContent, 'Person 87%');
assert.match(fields.metrics.textContent, /112 ms/);

respond = () => new Promise(resolve => { finishPreview = resolve; });
await advance(100);
fields.threshold.value = '85';
fields.threshold.oninput();
finishPreview(new Response(jpeg, {headers: {'X-People': '[[0,0,159,119,71]]'}}));
await settle();
assert.equal(fields.boxes.children.length, 0);

respond = () => new Response(jpeg, {headers: {'X-People': '[]'}});
await advance(100);
assert.deepEqual(calls.at(-1), ['/people.jpg?threshold=85', 'GET']);
assert.match(fields.count.textContent, /0$/);
respond = () => new Response(jpeg, {headers: {'X-People': '[[0,0,160,120,95]]'}});
await advance(100);
assert.match(fields.status.textContent, /Invalid person coordinates/);
assert.equal(fields.boxes.children.length, 0);
assert.equal(fields.camera.hidden, true);
// Hide while waiting for a retry. Resume immediately, once, then back off.
page.document.hidden = true;
page.document.visibilitychange();
assert.equal(timers.size, 0);
const beforeResume = calls.length;
respond = () => { throw Error('Disconnected'); };
page.document.hidden = false;
page.document.visibilitychange();
page.document.visibilitychange();
await settle();
assert.equal(calls.length, beforeResume + 1);
for (const delay of [2000, 4000, 8000]) await advance(delay);
respond = () => new Response(jpeg, {headers: {'X-People':'[]'}});
await advance(8000);
assert.equal(fields.camera.hidden, false);
respond = () => new Promise(resolve => { finishPreview = resolve; });
await advance(100);
page.document.hidden = true;
page.document.visibilitychange();
finishPreview(new Response('Camera busy', {status: 503}));
await settle();
assert.equal(timers.size, 0);
page.document.hidden = false;
respond = () => { throw Error('Disconnected'); };
page.document.visibilitychange();
await settle();
await advance(2000);
URL.revokeObjectURL(fields.camera.src);
console.log('PASS dashboard timeout, retry, paired features, invalid data, sensor test, detection boxes and stale responses');
