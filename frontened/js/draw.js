(function () {
  'use strict';
  var TM = window.TrafficMind;
  var colors = { paper: '#FBF7EE', cream: '#F2EBDD', ink: '#121212', grid: '#DDD3BF' };
  var levels = { free: '#3DB54A', moderate: '#FFD93B', heavy: '#FF8A3D', jammed: '#E5352B' };
  var blue = '#4A9BFF';

  function bounds(map) {
    var xs = map.nodes.map(function (node) { return node.x; });
    var ys = map.nodes.map(function (node) { return node.y; });
    var minX = Math.min.apply(null, xs), maxX = Math.max.apply(null, xs);
    var minY = Math.min.apply(null, ys), maxY = Math.max.apply(null, ys);
    // Give a single node or a straight-line network a finite viewport too.
    var fallback = Math.max(maxX - minX, maxY - minY, 100);
    return {
      centerX: (minX + maxX) / 2, centerY: (minY + maxY) / 2,
      width: maxX - minX || fallback, height: maxY - minY || fallback
    };
  }

  function streets(map) {
    var grouped = new Map();
    map.roads.forEach(function (road) {
      var key = Math.min(road.from, road.to) + ':' + Math.max(road.from, road.to);
      if (!grouped.has(key)) grouped.set(key, []);
      grouped.get(key).push(road);
    });
    return Array.from(grouped.values());
  }

  function geometry(map, width, height) {
    var box = bounds(map);
    // Twelve percent on each side, with a single scale for both map axes.
    var scale = Math.min(width / (box.width * 1.24), height / (box.height * 1.24));
    var u = Math.max(0.9, Math.min(1.6, width / 590));
    var nodes = map.nodes.map(function (node) {
      return { x: width / 2 + (node.x - box.centerX) * scale,
        y: height / 2 + (node.y - box.centerY) * scale };
    });
    var roads = map.roads.map(function (road) {
      var start = nodes[road.from], end = nodes[road.to];
      var length = Math.hypot(end.x - start.x, end.y - start.y);
      var dx = (end.x - start.x) / length, dy = (end.y - start.y) / length;
      // Screen y increases downwards: left-of-travel is (dy, -dx).
      var nx = dy, ny = -dx, offset = 7.5 * u;
      return { start: start, end: end, dx: dx, dy: dy, nx: nx, ny: ny,
        laneStart: { x: start.x + nx * offset, y: start.y + ny * offset },
        laneEnd: { x: end.x + nx * offset, y: end.y + ny * offset } };
    });
    return { nodes: nodes, roads: roads, scale: scale, u: u };
  }

  function line(ctx, start, end, width, color, dash) {
    ctx.beginPath();
    ctx.lineWidth = width;
    ctx.strokeStyle = color;
    ctx.setLineDash(dash || []);
    ctx.moveTo(start.x, start.y);
    ctx.lineTo(end.x, end.y);
    ctx.stroke();
  }

  function background(ctx, width, height) {
    ctx.fillStyle = colors.paper;
    ctx.fillRect(0, 0, width, height);
    ctx.beginPath();
    ctx.setLineDash([]);
    ctx.strokeStyle = colors.grid;
    ctx.globalAlpha = 0.55;
    ctx.lineWidth = 0.5;
    // Graph paper is a screen-space grid, independent of map coordinates.
    for (var x = 0; x <= width; x += 16) { ctx.moveTo(x, 0); ctx.lineTo(x, height); }
    for (var y = 0; y <= height; y += 16) { ctx.moveTo(0, y); ctx.lineTo(width, y); }
    ctx.stroke();
    ctx.globalAlpha = 1;
  }

  function nodeGlyph(ctx, point, type, u) {
    ctx.save();
    ctx.translate(point.x, point.y);
    ctx.scale(u, u);
    ctx.setLineDash([]);
    ctx.beginPath();
    ctx.arc(0, 0, 17, 0, Math.PI * 2);
    ctx.fillStyle = '#FFFFFF';
    ctx.fill();
    ctx.strokeStyle = colors.ink;
    ctx.lineWidth = 2.5;
    ctx.stroke();
    ctx.fillStyle = colors.ink;
    ctx.beginPath();
    if (type === 'hospital') {
      ctx.moveTo(-6, 0); ctx.lineTo(6, 0);
      ctx.moveTo(0, -6); ctx.lineTo(0, 6);
      ctx.stroke();
    } else if (type === 'fire_station') {
      ctx.moveTo(0, -8); ctx.lineTo(8, 6); ctx.lineTo(-8, 6);
      ctx.closePath(); ctx.fill();
    } else if (type === 'police_station') {
      ctx.moveTo(0, -9); ctx.lineTo(9, 0); ctx.lineTo(0, 9); ctx.lineTo(-9, 0);
      ctx.closePath(); ctx.fill();
    }
    ctx.restore();
  }

  function wrapLabel(ctx, text, maxWidth) {
    var lines = [], current = '';
    // Break long individual words as well as names with spaces.
    text.split(/\s+/).forEach(function (word) {
      if (current && ctx.measureText(current + ' ' + word).width <= maxWidth) {
        current += ' ' + word;
      } else {
        if (current) lines.push(current);
        current = '';
        Array.from(word).forEach(function (letter) {
          if (current && ctx.measureText(current + letter).width > maxWidth) {
            lines.push(current); current = '';
          }
          current += letter;
        });
      }
    });
    if (current) lines.push(current);
    return lines.length ? lines : [''];
  }

  function overlap(a, b) {
    return Math.max(0, Math.min(a.x + a.w, b.x + b.w) - Math.max(a.x, b.x)) *
      Math.max(0, Math.min(a.y + a.h, b.y + b.h) - Math.max(a.y, b.y));
  }

  function labels(ctx, map, layout, width, height, allNames) {
    var u = layout.u, placed = [], inset = 6 * u;
    ctx.font = (12 * u) + 'px "Space Mono", monospace';
    ctx.textBaseline = 'top';
    var ordered = map.nodes.filter(function (node) { return allNames || node.type !== 'junction'; });
    ordered.sort(function (a, b) { return Number(a.type === 'junction') - Number(b.type === 'junction') || a.id - b.id; });
    ordered.forEach(function (node) {
      var p = layout.nodes[node.id];
      var textLines = wrapLabel(ctx, node.name, Math.min(155 * u, width - 2 * inset - 8 * u));
      var w = Math.max.apply(null, textLines.map(function (text) { return ctx.measureText(text).width; })) + 8 * u;
      var h = textLines.length * 15 * u + 4 * u, gap = 23 * u;
      var candidates = [
        { x: p.x + gap, y: p.y - h / 2 }, { x: p.x - gap - w, y: p.y - h / 2 },
        { x: p.x - w / 2, y: p.y + gap }, { x: p.x - w / 2, y: p.y - gap - h },
        { x: p.x + gap, y: p.y + gap }, { x: p.x - gap - w, y: p.y + gap },
        { x: p.x + gap, y: p.y - gap - h }, { x: p.x - gap - w, y: p.y - gap - h }
      ];
      var best, bestScore = Infinity;
      candidates.forEach(function (candidate, index) {
        var box = { x: Math.max(inset, Math.min(width - inset - w, candidate.x)),
          y: Math.max(inset, Math.min(height - inset - h, candidate.y)), w: w, h: h };
        var score = index * 0.01;
        layout.nodes.forEach(function (other) {
          score += overlap(box, { x: other.x - 20 * u, y: other.y - 20 * u, w: 40 * u, h: 40 * u }) * 20;
        });
        placed.forEach(function (other) { score += overlap(box, other) * 10; });
        // Prefer labels in open paper rather than on top of a road casing.
        layout.roads.forEach(function (road) {
          for (var step = 1; step < 10; step++) {
            var x = road.start.x + (road.end.x - road.start.x) * step / 10;
            var y = road.start.y + (road.end.y - road.start.y) * step / 10;
            score += overlap(box, { x: x - 13 * u, y: y - 13 * u, w: 26 * u, h: 26 * u });
          }
        });
        if (score < bestScore) { best = box; bestScore = score; }
      });
      placed.push(best);
      ctx.fillStyle = colors.paper;
      ctx.fillRect(best.x, best.y, best.w, best.h);
      ctx.fillStyle = colors.ink;
      textLines.forEach(function (text, index) {
        ctx.fillText(text, best.x + 4 * u, best.y + (2 + index * 15) * u);
      });
    });
  }

  function vehiclePositions(map, layout, frame) {
    var queues = new Map(), slots = new Map(), positions = new Map();
    frame.vehicles.forEach(function (vehicle) {
      if (!vehicle.queued) return;
      if (!queues.has(vehicle.road)) queues.set(vehicle.road, []);
      queues.get(vehicle.road).push(vehicle);
    });
    queues.forEach(function (queue) {
      queue.sort(function (a, b) { return a.id - b.id; });
      var spacing = queue.length <= 8 ? 13 : Math.max(8, 91 / (queue.length - 1));
      queue.forEach(function (vehicle, index) { slots.set(vehicle.id, (46 + spacing * index) * layout.u); });
    });
    frame.vehicles.forEach(function (vehicle) {
      var road = layout.roads[vehicle.road], source = map.nodes[map.roads[vehicle.road].from];
      var point;
      if (vehicle.queued) {
        var distance = slots.get(vehicle.id);
        point = { x: road.laneEnd.x - road.dx * distance, y: road.laneEnd.y - road.dy * distance };
      } else {
        point = { x: road.laneStart.x + (vehicle.x - source.x) * layout.scale,
          y: road.laneStart.y + (vehicle.y - source.y) * layout.scale };
      }
      positions.set(vehicle.id, { x: point.x, y: point.y, vehicle: vehicle });
    });
    return positions;
  }

  function vehicleGlyph(ctx, point, type, u) {
    ctx.save(); ctx.translate(point.x, point.y); ctx.scale(u, u);
    ctx.setLineDash([]); ctx.strokeStyle = colors.ink;
    ctx.lineWidth = type === 'normal' ? 1.6 : 2;
    ctx.fillStyle = type === 'normal' ? '#FFFFFF' : blue;
    ctx.beginPath();
    if (type === 'normal' || type === 'ambulance') ctx.arc(0, 0, type === 'normal' ? 5 : 10, 0, Math.PI * 2);
    else if (type === 'fire_truck') { ctx.moveTo(0, -10); ctx.lineTo(10, 8); ctx.lineTo(-10, 8); ctx.closePath(); }
    else { ctx.moveTo(0, -10); ctx.lineTo(10, 0); ctx.lineTo(0, 10); ctx.lineTo(-10, 0); ctx.closePath(); }
    ctx.fill(); ctx.stroke();
    if (type === 'ambulance') {
      ctx.beginPath(); ctx.moveTo(-5, 0); ctx.lineTo(5, 0); ctx.moveTo(0, -5); ctx.lineTo(0, 5);
      ctx.lineWidth = 2.4; ctx.strokeStyle = '#FFFFFF'; ctx.stroke();
      ctx.beginPath(); ctx.arc(0, 0, 14, 0, Math.PI * 2);
      ctx.setLineDash([3, 3]); ctx.lineWidth = 1.5; ctx.strokeStyle = blue; ctx.stroke();
    }
    ctx.restore();
  }

  function drawSignals(ctx, map, layout, frame, incoming) {
    var byNode = new Map(frame.signals.map(function (signal) { return [signal.node, signal]; }));
    map.roads.forEach(function (road) {
      if (incoming[road.to] < 2) return;
      var signal = byNode.get(road.to), g = layout.roads[road.id], u = layout.u;
      var x = g.end.x - g.dx * 34 * u + g.nx * 22 * u;
      var y = g.end.y - g.dy * 34 * u + g.ny * 22 * u;
      var green = signal.green === road.id, priority = green && signal.preempted;
      ctx.setLineDash([]); ctx.fillStyle = colors.ink;
      ctx.beginPath(); ctx.arc(x, y, 6 * u, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = priority ? blue : green ? '#4ADE80' : '#FF3B30';
      ctx.beginPath(); ctx.arc(x, y, 3.6 * u, 0, Math.PI * 2); ctx.fill();
      if (priority) {
        ctx.strokeStyle = blue; ctx.lineWidth = 1.5 * u; ctx.setLineDash([2 * u, 2 * u]);
        ctx.beginPath(); ctx.arc(x, y, 10 * u, 0, Math.PI * 2); ctx.stroke();
      }
    });
    ctx.setLineDash([]);
  }

  function distanceToSegment(point, a, b) {
    var dx = b.x - a.x, dy = b.y - a.y;
    var t = Math.max(0, Math.min(1, ((point.x - a.x) * dx + (point.y - a.y) * dy) / (dx * dx + dy * dy)));
    return Math.hypot(point.x - a.x - t * dx, point.y - a.y - t * dy);
  }

  function create(canvas) {
    var ctx = canvas.getContext('2d');
    if (!ctx) throw new Error('This browser does not support a 2D canvas.');
    var map = null, grouped = [], showNames = false, snapshot = null, layout = null;
    var incoming = [], sceneFrame = null, dirty = true, width = 0, height = 0, density = 0;
    var positionCache = new WeakMap(), hitVehicles = [];
    var base = document.createElement('canvas'), nodeLayer = document.createElement('canvas'), scene = document.createElement('canvas');

    function prepareLayer(layer, dpr) {
      layer.width = canvas.width; layer.height = canvas.height;
      var context = layer.getContext('2d'); context.setTransform(dpr, 0, 0, dpr, 0, 0); return context;
    }

    function rebuild(dpr) {
      layout = geometry(map, width, height); positionCache = new WeakMap();
      var baseCtx = prepareLayer(base, dpr), nodesCtx = prepareLayer(nodeLayer, dpr);
      background(baseCtx, width, height);
      grouped.forEach(function (roads) {
        var road = layout.roads[roads[0].id];
        line(baseCtx, road.start, road.end, 25 * layout.u, colors.ink);
      });
      map.nodes.forEach(function (node) { nodeGlyph(nodesCtx, layout.nodes[node.id], node.type, layout.u); });
      labels(nodesCtx, map, layout, width, height, showNames);
      prepareLayer(scene, dpr); sceneFrame = null; dirty = false;
    }

    function makeScene(frame) {
      var context = scene.getContext('2d'), u = layout.u;
      context.clearRect(0, 0, width, height);
      context.drawImage(base, 0, 0, width, height); context.lineCap = 'butt';
      layout.roads.forEach(function (road, id) {
        var state = frame && frame.roads[id];
        line(context, road.laneStart, road.laneEnd, 9 * u, state ? state.closed ? colors.paper : levels[state.level] : colors.grid);
      });
      grouped.forEach(function (roads) {
        var road = layout.roads[roads[0].id];
        line(context, road.start, road.end, 1.5 * u, colors.cream, [6 * u, 6 * u]);
      });
      if (frame) {
        frame.roads.forEach(function (state) {
          if (!state.closed) return;
          var road = layout.roads[state.id];
          line(context, road.laneStart, road.laneEnd, 3 * u, colors.ink, [4 * u, 7 * u]);
          var x = (road.laneStart.x + road.laneEnd.x) / 2, y = (road.laneStart.y + road.laneEnd.y) / 2;
          line(context, { x: x - 5 * u, y: y - 5 * u }, { x: x + 5 * u, y: y + 5 * u }, 2 * u, colors.ink);
          line(context, { x: x - 5 * u, y: y + 5 * u }, { x: x + 5 * u, y: y - 5 * u }, 2 * u, colors.ink);
        });
        frame.signals.forEach(function (signal) {
          if (!signal.preempted || signal.green < 0) return;
          var road = layout.roads[signal.green]; context.lineCap = 'round';
          line(context, road.laneStart, road.laneEnd, 3.5 * u, blue, [2 * u, 7 * u]);
        });
      }
      context.lineCap = 'butt'; context.setLineDash([]);
      context.drawImage(nodeLayer, 0, 0, width, height);
      if (frame) drawSignals(context, map, layout, frame, incoming);
      sceneFrame = frame;
    }

    function positions(frame) {
      if (!positionCache.has(frame)) positionCache.set(frame, vehiclePositions(map, layout, frame));
      return positionCache.get(frame);
    }

    function render() {
      var rect = canvas.getBoundingClientRect();
      if (rect.width <= 0 || rect.height <= 0) return;
      var dpr = window.devicePixelRatio || 1;
      var pixelWidth = Math.round(rect.width * dpr), pixelHeight = Math.round(rect.height * dpr);
      if (canvas.width !== pixelWidth || canvas.height !== pixelHeight || density !== dpr || width !== rect.width || height !== rect.height) {
        canvas.width = pixelWidth; canvas.height = pixelHeight;
        dirty = true;
      }
      width = rect.width; height = rect.height; density = dpr;
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      if (!map) { background(ctx, width, height); return; }
      var wasDirty = dirty;
      if (dirty) rebuild(dpr);
      var frame = snapshot && snapshot.current;
      if (wasDirty || sceneFrame !== frame) makeScene(frame);
      ctx.drawImage(scene, 0, 0, width, height); hitVehicles = [];
      if (!snapshot) return;
      var current = positions(frame), next = positions(snapshot.next), previous = positions(snapshot.previous);
      var cars = [], emergency = [];
      current.forEach(function (point, id) {
        var target = next.get(id), old = previous.get(id), vehicle = point.vehicle;
        var x = point.x, y = point.y;
        if (target && vehicle.road === target.vehicle.road && !vehicle.queued && !target.vehicle.queued) {
          x += (target.x - x) * snapshot.alpha; y += (target.y - y) * snapshot.alpha;
        }
        var entry = { x: x, y: y, vehicle: vehicle,
          opacity: !old || old.vehicle.road !== vehicle.road ? snapshot.fade : 1 };
        (vehicle.type === 'normal' ? cars : emergency).push(entry);
      });
      hitVehicles = cars.concat(emergency);
      hitVehicles.forEach(function (point) {
        ctx.globalAlpha = point.opacity;
        vehicleGlyph(ctx, point, point.vehicle.type, layout.u);
      });
      ctx.globalAlpha = 1;
    }

    return {
      render: render,
      setMap: function (next) {
        map = next; grouped = streets(next); snapshot = null; dirty = true;
        incoming = map.nodes.map(function () { return 0; });
        map.roads.forEach(function (road) { incoming[road.to]++; }); render();
      },
      setNames: function (enabled) { showNames = enabled; dirty = true; render(); },
      setSnapshot: function (next) { snapshot = next; render(); },
      hitTest: function (point) {
        if (!map || !layout) return null;
        for (var i = hitVehicles.length - 1; i >= 0; i--) {
          var car = hitVehicles[i];
          if (car.opacity > 0 && Math.hypot(point.x - car.x, point.y - car.y) <= Math.max(12, (car.vehicle.type === 'normal' ? 5 : 14) * layout.u)) {
            return car.vehicle.type.replace(/_/g, ' ') + ' #' + car.vehicle.id + ' · ' + (car.vehicle.queued ? 'queued' : 'moving') +
              ' · destination: ' + map.nodes[car.vehicle.destination].name;
          }
        }
        for (var n = 0; n < map.nodes.length; n++) {
          if (Math.hypot(point.x - layout.nodes[n].x, point.y - layout.nodes[n].y) <= Math.max(12, 17 * layout.u)) {
            return map.nodes[n].name + ' · ' + map.nodes[n].type.replace(/_/g, ' ');
          }
        }
        var closest = -1, distance = Infinity;
        layout.roads.forEach(function (road, index) {
          var value = distanceToSegment(point, road.laneStart, road.laneEnd);
          if (value <= 12 && value < distance) { closest = index; distance = value; }
        });
        if (closest < 0) return null;
        var road = map.roads[closest], state = snapshot && snapshot.current.roads[closest];
        return map.nodes[road.from].name + ' → ' + map.nodes[road.to].name + (state ?
          ' · ' + (state.closed ? 'closed' : state.level) + ' · ' + state.vehicles + '/' + road.capacity + ' vehicles · queue ' + state.queue : '');
      }
    };
  }

  TM.draw = { bounds: bounds, streets: streets, geometry: geometry, vehiclePositions: vehiclePositions, create: create };
}());
