(function () {
  'use strict';
  var TM = window.TrafficMind;
  var nodeTypes = ['junction', 'hospital', 'fire_station', 'police_station'];

  function validateMap(map) {
    if (!map || !Array.isArray(map.nodes) || !map.nodes.length || !Array.isArray(map.roads)) {
      throw new Error('Choose a map.json containing a nonempty nodes array and a roads array.');
    }
    map.nodes.forEach(function (node, index) {
      if (!node || node.id !== index || typeof node.name !== 'string' ||
          !Number.isFinite(node.x) || !Number.isFinite(node.y) || !nodeTypes.includes(node.type)) {
        throw new Error('Invalid node at index ' + index + ': check id, name, x, y and type.');
      }
    });
    var directions = new Set();
    map.roads.forEach(function (road, index) {
      if (!road || road.id !== index || !Number.isInteger(road.from) || !Number.isInteger(road.to) ||
          !map.nodes[road.from] || !map.nodes[road.to] || road.from === road.to ||
          !['length', 'speed', 'capacity'].every(function (key) { return Number.isFinite(road[key]) && road[key] > 0; })) {
        throw new Error('Invalid road at index ' + index + ': check id, endpoints, length, speed and capacity.');
      }
      var from = map.nodes[road.from], to = map.nodes[road.to];
      if (from.x === to.x && from.y === to.y) {
        throw new Error('Road ' + road.id + ' has coincident endpoints; its lane direction cannot be drawn.');
      }
      var key = road.from + ':' + road.to;
      if (directions.has(key)) throw new Error('Duplicate road direction at road ' + road.id + '.');
      directions.add(key);
    });
    return map;
  }

  function validateManifest(manifest) {
    if (!manifest || !Array.isArray(manifest.scenarios) || !manifest.scenarios.length) {
      throw new Error('scenarios.json must contain a nonempty scenarios array.');
    }
    var ids = new Set();
    manifest.scenarios.forEach(function (scenario) {
      if (!scenario || !['id', 'title', 'folder'].every(function (key) {
        return typeof scenario[key] === 'string' && scenario[key].trim().length > 0;
      }) || ids.has(scenario.id)) throw new Error('Each scenario needs a unique id, title and relative folder.');
      // Keep all map requests beside the manifest, including for custom data roots.
      if (scenario.folder.split('/').some(function (part) { return !part || part === '..' || part === '.'; }) ||
          /[\\:#?%]/.test(scenario.folder) || scenario.folder.startsWith('/')) {
        throw new Error('Scenario ' + scenario.id + ' must use a relative folder inside the data directory.');
      }
      ids.add(scenario.id);
    });
    return manifest;
  }

  async function readJSON(url) {
    var response = await fetch(url);
    if (!response.ok) throw new Error('Could not load ' + url.pathname + ' (HTTP ' + response.status + ').');
    try { return await response.json(); }
    catch (error) { throw new Error('Invalid JSON in ' + url.pathname + '.'); }
  }

  function dataURL() {
    var root = TM.config.dataRoot.replace(/\/?$/, '/');
    var url = new URL(root, document.baseURI);
    if (url.origin !== location.origin) throw new Error('dataRoot must be on this local server.');
    return url;
  }

  function validateFrame(frame, map, expectedTick) {
    if (!frame || frame.tick !== expectedTick || !Number.isFinite(frame.clock) || !frame.stats ||
        !['roads', 'signals', 'vehicles', 'incidents'].every(function (key) { return Array.isArray(frame[key]); })) {
      throw new Error('Invalid frame at tick ' + expectedTick + '. Check tick, clock, stats and snapshot arrays.');
    }
    if (frame.roads.length !== map.roads.length || frame.signals.length !== map.nodes.length) {
      throw new Error('Frame at tick ' + expectedTick + ' does not match this map.');
    }
    frame.roads.forEach(function (road, id) {
      if (road.id !== id || !['free', 'moderate', 'heavy', 'jammed'].includes(road.level) ||
          typeof road.closed !== 'boolean' || !Number.isFinite(road.vehicles) || !Number.isFinite(road.queue)) {
        throw new Error('Invalid road state at tick ' + expectedTick + ', road ' + id + '.');
      }
    });
    var nodes = new Set();
    frame.signals.forEach(function (signal) {
      var road = map.roads[signal.green];
      if (!Number.isInteger(signal.node) || !map.nodes[signal.node] || nodes.has(signal.node) ||
          typeof signal.preempted !== 'boolean' ||
          (signal.green !== -1 && (!road || road.to !== signal.node))) {
        throw new Error('Invalid incoming signal road at tick ' + expectedTick + '.');
      }
      nodes.add(signal.node);
    });
    var ids = new Set();
    frame.vehicles.forEach(function (vehicle) {
      if (!Number.isInteger(vehicle.id) || ids.has(vehicle.id) || !Number.isInteger(vehicle.road) ||
          !map.roads[vehicle.road] || !map.nodes[vehicle.destination] ||
          !['normal', 'ambulance', 'fire_truck', 'police_car'].includes(vehicle.type) ||
          !Number.isFinite(vehicle.x) || !Number.isFinite(vehicle.y) || typeof vehicle.queued !== 'boolean') {
        throw new Error('Invalid vehicle at tick ' + expectedTick + '.');
      }
      ids.add(vehicle.id);
    });
    frame.incidents.forEach(function (incident) {
      if (!Number.isInteger(incident.id) || !map.roads[incident.road] || !Number.isFinite(incident.endTick)) {
        throw new Error('Invalid incident at tick ' + expectedTick + '.');
      }
    });
    if (!Number.isFinite(frame.stats.emergencyCompleted)) throw new Error('Missing emergencyCompleted at tick ' + expectedTick + '.');
    return frame;
  }

  function createRecording(text, map) {
    var lines = text.replace(/^\uFEFF/, '').split(/\r?\n/).filter(function (line) { return line.trim(); });
    if (!lines.length) throw new Error('frames.jsonl is empty.');
    // Index timestamps without retaining parsed snapshots. Bodies live in an eight-frame LRU.
    var ticks = lines.map(function (line, index) {
      var match = /"tick"\s*:\s*(\d+)/.exec(line);
      if (!match) throw new Error('Missing tick on frame line ' + (index + 1) + '.');
      return Number(match[1]);
    });
    ticks.forEach(function (tick, index) {
      if (index && tick <= ticks[index - 1]) throw new Error('Frame ticks must increase (line ' + (index + 1) + ').');
    });
    var cache = new Map(), markers = null;
    function get(index) {
      if (!Number.isInteger(index) || index < 0 || index >= lines.length) throw new Error('Frame index is out of range.');
      if (cache.has(index)) {
        var hit = cache.get(index); cache.delete(index); cache.set(index, hit); return hit;
      }
      var frame;
      try { frame = JSON.parse(lines[index]); }
      catch (error) { throw new Error('Invalid JSON on frame line ' + (index + 1) + '.'); }
      validateFrame(frame, map, ticks[index]);
      cache.set(index, frame);
      if (cache.size > 8) cache.delete(cache.keys().next().value);
      return frame;
    }
    function indexAt(tick) {
      var low = 0, high = ticks.length - 1;
      while (low < high) {
        var middle = Math.ceil((low + high) / 2);
        if (ticks[middle] <= tick) low = middle; else high = middle - 1;
      }
      return low;
    }
    async function indexEvents(cancelled) {
      if (markers) return markers;
      var events = [], previous = null;
      for (var i = 0; i < lines.length; i++) {
        if (cancelled && cancelled()) return null;
        var frame = get(i);
        var oldIncidents = new Set(previous ? previous.incidents.map(function (x) { return x.id; }) : []);
        var incidents = new Set(frame.incidents.map(function (x) { return x.id; }));
        frame.incidents.forEach(function (incident) {
          if (!oldIncidents.has(incident.id)) events.push({ tick: frame.tick, kind: 'incident', label: 'Incident started' });
        });
        if (previous) previous.incidents.forEach(function (incident) {
          if (!incidents.has(incident.id)) events.push({ tick: frame.tick, kind: 'incident', label: 'Incident cleared' });
        });
        var oldVehicles = new Set(previous ? previous.vehicles.map(function (x) { return x.id; }) : []);
        frame.vehicles.forEach(function (vehicle) {
          if (vehicle.type !== 'normal' && !oldVehicles.has(vehicle.id)) {
            events.push({ tick: frame.tick, kind: 'emergency', label: vehicle.type.replace(/_/g, ' ') + ' appeared' });
          }
        });
        var arrivals = frame.stats.emergencyCompleted - (previous ? previous.stats.emergencyCompleted : 0);
        if (arrivals > 0) events.push({ tick: frame.tick, kind: 'emergency', label: arrivals + ' emergency arrival' + (arrivals === 1 ? '' : 's') });
        previous = frame;
        // A cooperative sequential scan builds timeline markers without keeping every frame.
        if (i % 8 === 7) await new Promise(function (resolve) { setTimeout(resolve, 0); });
      }
      markers = events;
      return events;
    }
    get(0);
    return { get: get, indexAt: indexAt, indexEvents: indexEvents, ticks: ticks,
      count: lines.length, firstTick: ticks[0], lastTick: ticks[ticks.length - 1],
      cacheSize: function () { return cache.size; } };
  }

  TM.data = {
    validateMap: validateMap,
    validateManifest: validateManifest,
    createRecording: createRecording,
    loadManifest: async function () {
      return validateManifest(await readJSON(new URL('scenarios.json', dataURL())));
    },
    loadMap: async function (scenario) {
      var folder = scenario.folder.split('/').map(encodeURIComponent).join('/') + '/map.json';
      return validateMap(await readJSON(new URL(folder, dataURL())));
    },
    loadRecording: async function (scenario, map) {
      var folder = scenario.folder.split('/').map(encodeURIComponent).join('/') + '/frames.jsonl';
      var response = await fetch(new URL(folder, dataURL()));
      if (!response.ok) throw new Error('Could not load frames.jsonl (HTTP ' + response.status + ').');
      return createRecording(await response.text(), map);
    },
    readMapFile: async function (file) {
      var map;
      try { map = JSON.parse(await file.text()); }
      catch (error) { throw new Error('The selected file is not readable JSON. Choose a scenario’s map.json.'); }
      return validateMap(map);
    }
  };
}());
