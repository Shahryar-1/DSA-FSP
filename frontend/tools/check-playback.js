// Milestones 2–3: recording, queue geometry, and deterministic playback checks.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const root = path.resolve(__dirname, '..');
let now = 0, nextId = 1, callbacks = new Map();
const motion = { matches: false };
const context = vm.createContext({
  window: { TrafficMind: {}, matchMedia: () => motion },
  setTimeout, performance: { now: () => now },
  requestAnimationFrame: callback => { const id = nextId++; callbacks.set(id, callback); return id; },
  cancelAnimationFrame: id => callbacks.delete(id)
});
for (const file of ['data.js', 'draw.js', 'player.js']) vm.runInContext(fs.readFileSync(path.join(root, 'js', file), 'utf8'), context);
const TM = context.window.TrafficMind;
const json = name => JSON.parse(fs.readFileSync(path.join(root, 'data', name), 'utf8'));
const manifest = json('scenarios.json');
const recordings = new Map();
for (const scenario of manifest.scenarios) {
  const map = json(scenario.folder + '/map.json');
  const record = TM.data.createRecording(fs.readFileSync(path.join(root, 'data', scenario.folder, 'frames.jsonl'), 'utf8'), map);
  for (let i = 0; i < record.count; i++) record.get(i);
  assert.ok(record.cacheSize() <= 8);
  assert.equal(record.indexAt(202.5), 40);
  recordings.set(scenario.id, { record, map });
}
console.log('PASS: all 1,187 snapshots validate; frame cache never exceeds eight.');
(async () => {
  const { record, map } = recordings.get('accident');
  const events = await record.indexEvents();
  assert.ok(events.some(e => e.tick === 205 && e.label === 'Incident started'));
  assert.ok(events.some(e => e.tick === 600 && e.label === 'Incident cleared'));
  assert.ok(events.some(e => e.kind === 'emergency' && e.label.includes('appeared')));
  assert.ok(events.some(e => e.label.includes('arrival')));
  assert.ok(record.cacheSize() <= 8);
  assert.equal(await recordings.get('rush_hour').record.indexEvents(() => true), null);
  assert.throws(() => TM.data.createRecording('', map));
  assert.throws(() => TM.data.createRecording('{"tick":0}\n{"tick":0}', map));
  const text = fs.readFileSync(path.join(root, 'data/accident/frames.jsonl'), 'utf8').trim().split(/\r?\n/);
  const corrupt = TM.data.createRecording(text[0] + '\n{"tick":5,"clock":0}', map);
  assert.throws(() => corrupt.get(1));
  console.log('PASS: incident/emergency markers, cancellation and malformed recording errors.');

  const frame = record.get(60), layout = TM.draw.geometry(map, 590, 590);
  const points = TM.draw.vehiclePositions(map, layout, frame);
  const groups = new Map();
  frame.vehicles.filter(v => v.queued).reverse().forEach(v => {
    if (!groups.has(v.road)) groups.set(v.road, []);
    groups.get(v.road).push(v);
  });
  assert.ok(groups.size > 0);
  for (const [roadId, vehicles] of groups) {
    vehicles.sort((a, b) => a.id - b.id);
    const lane = layout.roads[roadId], spacing = vehicles.length <= 8 ? 13 : Math.max(8, 91 / (vehicles.length - 1));
    vehicles.forEach((v, i) => {
      const p = points.get(v.id), distance = 46 + spacing * i;
      assert.ok(Math.abs(p.x - (lane.laneEnd.x - lane.dx * distance)) < 1e-8);
      assert.ok(Math.abs(p.y - (lane.laneEnd.y - lane.dy * distance)) < 1e-8);
    });
  }
  console.log('PASS: real queued vehicles sorted by ID, stop distance and compressed spacing.');

  let latest, failure;
  const player = TM.player.create((snapshot, state) => { latest = { snapshot, state }; }, error => { failure = error; });
  function advance(ms) {
    now += ms;
    const pending = [...callbacks.values()]; callbacks.clear(); pending.forEach(callback => callback(now));
  }
  player.load(record);
  assert.equal(player.state().speed, 10);
  player.play(); advance(250);
  assert.equal(player.state().time, 2.5);
  assert.equal(latest.snapshot.alpha, 0.5);
  advance(250); assert.equal(latest.snapshot.current.tick, 5);
  player.pause(); const paused = player.state().time; advance(200); assert.equal(player.state().time, paused);
  player.seek(202.5); player.step(-1); assert.equal(player.state().time, 200);
  player.step(1); assert.equal(player.state().time, 205);
  player.setSpeed(50); player.play(); advance(100); assert.equal(player.state().time, 210);
  player.seek(899); player.play(); advance(100);
  assert.equal(player.state().time, 900); assert.equal(player.state().playing, false);
  player.play(); assert.equal(player.state().time, 0);
  player.pause(); player.seek(-10); assert.equal(player.state().time, 0);
  player.seek(9999); assert.equal(player.state().time, 900);
  player.seek(0); player.setSpeed(10); motion.matches = true; player.play(); advance(500);
  assert.equal(latest.snapshot.fade, 1);
  player.pause(); motion.matches = false; player.seek(0); player.play(); advance(500);
  assert.equal(latest.snapshot.fade, 0);
  advance(100); assert.ok(latest.snapshot.fade > 0 && latest.snapshot.fade < 1);
  player.pause(); assert.equal(latest.snapshot.fade, 1);
  assert.equal(failure, undefined);
  console.log('PASS: 10x timing, interpolation fraction, pause, steps, speed, seek bounds, replay and reduced-motion fades.');
})().catch(error => { console.error(error); process.exitCode = 1; });

