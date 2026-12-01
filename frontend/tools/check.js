// Development checks only; the viewer itself never loads recordings in Milestone 1.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const root = path.resolve(__dirname, '..');
const context = vm.createContext({ window: { TrafficMind: {} } });
['data.js', 'draw.js'].forEach(file => vm.runInContext(fs.readFileSync(path.join(root, 'js', file), 'utf8'), context));
const { data, draw } = context.window.TrafficMind;
const manifest = data.validateManifest(JSON.parse(fs.readFileSync(path.join(root, 'data/scenarios.json'), 'utf8')));
let frameCount = 0;
const maps = new Map();
for (const scenario of manifest.scenarios) {
  const dir = path.join(root, 'data', scenario.folder);
  const map = data.validateMap(JSON.parse(fs.readFileSync(path.join(dir, 'map.json'), 'utf8')));
  maps.set(scenario.id, map);
  const lines = fs.readFileSync(path.join(dir, 'frames.jsonl'), 'utf8').trim().split(/\r?\n/);
  assert.equal(lines.length, scenario.frames, scenario.id + ': frame count');
  lines.forEach((line, index) => {
    const frame = JSON.parse(line);
    assert.equal(frame.tick, index * scenario.frameEvery);
    assert.equal(frame.roads.length, map.roads.length);
    assert.equal(frame.signals.length, map.nodes.length);
    frame.roads.forEach((road, id) => assert.equal(road.id, id));
    frame.vehicles.forEach(vehicle => {
      assert.ok(map.roads[vehicle.road], 'vehicle references an existing road');
      assert.ok(map.nodes[vehicle.destination], 'vehicle references an existing destination');
    });
    if (index === lines.length - 1) {
      assert.equal(frame.tick, scenario.ticks);
      Object.entries(scenario.summary).forEach(([key, value]) => assert.equal(frame.stats[key], value, scenario.id + ': ' + key));
    }
  });
  frameCount += lines.length;
}
console.log('PASS: ' + manifest.scenarios.length + ' maps and ' + frameCount + ' recorded frames; manifest summaries match final frames.');

const grid = maps.get('rush_hour'), city = maps.get('city_rush_hour');
assert.equal(draw.streets(grid).length, 12);
assert.equal(draw.streets(city).length, 29);
assert.equal(draw.streets(city).filter(roads => roads.length === 1).length, 1);
for (const map of [grid, city]) {
  for (const [width, height] of [[288, 420], [358, 420], [704, 704], [850, 575], [1440, 900]]) {
    const layout = draw.geometry(map, width, height);
    assert.ok(layout.u >= 0.9 && layout.u <= 1.6);
    layout.nodes.forEach(point => {
      assert.ok(point.x >= 0 && point.x <= width && point.y >= 0 && point.y <= height);
    });
    map.roads.forEach(road => {
      const lane = layout.roads[road.id];
      assert.ok(Math.abs(Math.hypot(lane.nx, lane.ny) - 1) < 1e-10);
      assert.ok(Math.abs(lane.dx * lane.nx + lane.dy * lane.ny) < 1e-10);
      assert.ok(Math.abs(Math.hypot(lane.laneStart.x - lane.start.x, lane.laneStart.y - lane.start.y) - 7.5 * layout.u) < 1e-10);
      const reverse = map.roads.find(other => other.from === road.to && other.to === road.from);
      if (reverse) {
        const other = layout.roads[reverse.id];
        assert.ok(Math.abs(Math.hypot(lane.laneStart.x - other.laneEnd.x, lane.laneStart.y - other.laneEnd.y) - 15 * layout.u) < 1e-10);
      }
    });
  }
}
const layout = draw.geometry(grid, 590, 590);
assert.ok(layout.roads[0].laneStart.y < layout.roads[0].start.y, 'eastbound traffic is north of centre');
assert.ok(layout.roads[1].laneStart.y > layout.roads[1].start.y, 'westbound traffic is south of centre');
assert.ok(layout.roads[12].laneStart.x > layout.roads[12].start.x, 'southbound traffic is east of centre');
console.log('PASS: uniform fit, left-hand offsets, opposing lane separation and one-way street grouping.');

const single = { nodes: [{ id: 0, name: 'Only node', x: -40, y: 100, type: 'junction' }], roads: [] };
data.validateMap(single);
const singleLayout = draw.geometry(single, 320, 420);
assert.equal(singleLayout.nodes[0].x, 160);
assert.equal(singleLayout.nodes[0].y, 210);
assert.ok(Number.isFinite(singleLayout.scale));
for (const bad of [null, {}, { nodes: [], roads: [] }, { nodes: [{ ...single.nodes[0], id: 1 }], roads: [] }]) {
  assert.throws(() => data.validateMap(bad));
}
const broken = JSON.parse(JSON.stringify(grid));
broken.roads[0].to = 999;
assert.throws(() => data.validateMap(broken));
const duplicate = JSON.parse(JSON.stringify(grid));
duplicate.roads.push({ ...duplicate.roads[0], id: duplicate.roads.length });
assert.throws(() => data.validateMap(duplicate));
assert.throws(() => data.validateManifest({ scenarios: [{ id: 'bad', title: 'Bad', folder: '../outside' }] }));
console.log('PASS: single-node geometry and invalid-data errors.');
for (const font of ['Bungee-Regular-latin.woff2', 'SpaceMono-Regular-latin.woff2']) {
  assert.equal(fs.readFileSync(path.join(root, 'fonts', font)).subarray(0, 4).toString(), 'wOF2');
}
const html = fs.readFileSync(path.join(root, 'index.html'), 'utf8');
assert.ok(!/<script[^>]+type=["']module/.test(html));
assert.ok(!/(?:src|href)=["']https?:/.test(html));
console.log('PASS: local WOFF2 fonts, classic scripts and local page assets.');
