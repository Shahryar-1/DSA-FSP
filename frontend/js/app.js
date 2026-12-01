(function () {
  'use strict';
  var TM = window.TrafficMind;
  var byId = function (id) { return document.getElementById(id); };
  var scenarioSelect = byId('scenario'), fileInput = byId('map-file'), canvas = byId('map-canvas');
  var canvasWrap = byId('canvas-wrap'), status = byId('status'), errorBox = byId('error');
  var playback = byId('playback'), timeline = byId('timeline'), eventJump = byId('event-jump');
  var tooltip = byId('map-tooltip'), renderer = TM.draw.create(canvas);
  var scenarios = [], requestId = 0, activeId = '', activeRecording = null, hasMap = false, localOption = null;
  var cache = new Map(), pointer = null, lastClock = '', lastTick = '', loading = false;

  function clockText(seconds) {
    var value = ((Math.floor(seconds) % 86400) + 86400) % 86400;
    return [Math.floor(value / 3600), Math.floor(value / 60) % 60, value % 60].map(function (n) { return String(n).padStart(2, '0'); }).join(':');
  }
  function updateTooltip() {
    var text = pointer && renderer.hitTest(pointer);
    tooltip.hidden = !text;
    if (!text) return;
    tooltip.textContent = text;
    var rect = canvasWrap.getBoundingClientRect();
    tooltip.style.left = Math.max(8, Math.min(pointer.x + 14, rect.width - tooltip.offsetWidth - 8)) + 'px';
    tooltip.style.top = Math.max(8, Math.min(pointer.y + 16, rect.height - tooltip.offsetHeight - 8)) + 'px';
  }
  var player = TM.player.create(function (snapshot, state) {
    renderer.setSnapshot(snapshot);
    playback.disabled = loading || !state.recording;
    byId('map-mode').textContent = snapshot ? state.playing ? 'Playing · recorded data' : 'Paused · recorded data' : 'Static map';
    byId('play').textContent = state.playing ? 'Pause' : state.recording && state.time >= state.recording.lastTick ? 'Replay' : 'Play';
    byId('play').setAttribute('aria-pressed', String(state.playing));
    if (snapshot) {
      timeline.value = state.time;
      var clock = clockText(snapshot.current.clock + state.time - snapshot.current.tick);
      var tick = 'Tick ' + Math.floor(state.time) + ' / ' + state.recording.lastTick;
      if (clock !== lastClock) { byId('clock').textContent = clock; lastClock = clock; }
      if (tick !== lastTick) { byId('tick').textContent = tick; lastTick = tick; }
      timeline.setAttribute('aria-valuetext', clock + ', tick ' + Math.floor(state.time));
      byId('step-back').disabled = state.time <= state.recording.firstTick;
      byId('step-forward').disabled = state.time >= state.recording.lastTick;
      byId('play').disabled = state.recording.count < 2;
    }
    updateTooltip();
  }, function (error) {
    errorBox.textContent = error.message + ' Playback stopped. Choose another recording.';
    errorBox.hidden = false;
    byId('play').textContent = 'Play'; byId('play').setAttribute('aria-pressed', 'false');
    byId('map-mode').textContent = 'Playback stopped';
  });

  byId('course-line').textContent = TM.config.course + ', ' + TM.config.university + '.';
  function clearError() { errorBox.hidden = true; errorBox.textContent = ''; }
  function reportError(error) {
    loading = false;
    playback.disabled = !activeRecording;
    status.textContent = hasMap ? 'The previous recording is still displayed.' : 'No map loaded.';
    errorBox.textContent = error.message + ' Choose map.json and frames.jsonl from the same scenario folder.';
    errorBox.hidden = false; scenarioSelect.value = activeId;
  }
  function resetMarkers(recording) {
    byId('markers').replaceChildren(); eventJump.replaceChildren(new Option(recording ? 'Indexing events…' : 'No recording loaded', ''));
    eventJump.disabled = true;
  }
  async function showMarkers(recording, request) {
    try {
      var events = await recording.indexEvents(function () { return request !== requestId; });
      if (!events || request !== requestId) return;
      var groups = new Map();
      events.forEach(function (event) {
        if (!groups.has(event.tick)) groups.set(event.tick, []);
        groups.get(event.tick).push(event);
      });
      eventJump.replaceChildren(new Option(events.length ? 'Choose an incident or emergency…' : 'No incidents or emergencies in this run', ''));
      eventJump.disabled = !events.length;
      groups.forEach(function (items, tick) {
        var label = items.map(function (event) { return event.label; }).join('; ');
        eventJump.appendChild(new Option('Tick ' + tick + ' · ' + label, tick));
        var marker = document.createElement('span');
        marker.className = 'marker ' + (items.some(function (x) { return x.kind === 'emergency'; }) ? 'emergency' : 'incident');
        marker.style.left = (100 * (tick - recording.firstTick) / Math.max(1, recording.lastTick - recording.firstTick)) + '%';
        marker.title = 'Tick ' + tick + ': ' + label; byId('markers').appendChild(marker);
      });
    } catch (error) {
      if (request !== requestId) return;
      player.pause(); errorBox.textContent = error.message; errorBox.hidden = false;
      eventJump.replaceChildren(new Option('Event indexing failed', '')); eventJump.disabled = true;
    }
  }

  function display(map, recording, title, source) {
    var grouped = TM.draw.streets(map), twoWay = grouped.filter(function (roads) { return roads.length === 2; }).length;
    byId('node-count').textContent = map.nodes.length; byId('road-count').textContent = map.roads.length;
    byId('two-way-count').textContent = twoWay; byId('one-way-count').textContent = grouped.length - twoWay;
    byId('map-title').textContent = title;
    byId('node-list').replaceChildren();
    map.nodes.forEach(function (node) {
      var item = document.createElement('li'); item.textContent = node.id + ' · ' + node.name + ' (' + node.type.replace(/_/g, ' ') + ')';
      byId('node-list').appendChild(item);
    });
    var box = TM.draw.bounds(map);
    canvasWrap.style.setProperty('--map-ratio', String(box.width / box.height));
    canvas.setAttribute('aria-label', title + ': ' + map.nodes.length + ' intersections and ' + map.roads.length +
      ' directed roads. Lane colours show congestion. Blue marks emergency vehicles and priority signals. See the legend below.');
    byId('empty-map').hidden = true;
    renderer.setMap(map); pointer = null; tooltip.hidden = true;
    hasMap = true; activeRecording = recording; loading = false;
    resetMarkers(recording);
    timeline.min = recording ? recording.firstTick : 0; timeline.max = recording ? recording.lastTick : 1;
    byId('duration').textContent = recording ? recording.count + ' saved frames · ' + (recording.lastTick - recording.firstTick) + ' seconds' : '';
    lastClock = ''; lastTick = '';
    if (!recording) { byId('clock').textContent = '00:00:00'; byId('tick').textContent = 'No recording'; }
    player.load(recording);
    status.textContent = source + (recording ? ' · ' + recording.count + ' frames loaded. Press Play to start.' : ' · Static map. Choose both data files to replay.');
    clearError();
    if (recording) showMarkers(recording, requestId);
  }

  async function selectScenario(id, initialTick) {
    var scenario = scenarios.find(function (item) { return item.id === id; });
    if (!scenario) return;
    var request = ++requestId;
    player.pause(); loading = true; playback.disabled = true; clearError();
    status.textContent = 'Loading ' + scenario.title + '…';
    try {
      var data = cache.get(id);
      if (!data) {
        var map = await TM.data.loadMap(scenario);
        if (request !== requestId) return;
        var recording = await TM.data.loadRecording(scenario, map);
        data = { map: map, recording: recording };
      }
      if (request !== requestId) return;
      cache.delete(id); cache.set(id, data);
      if (cache.size > 3) cache.delete(cache.keys().next().value);
      activeId = id;
      display(data.map, data.recording, scenario.title, scenario.title);
      if (Number.isFinite(initialTick)) player.seek(initialTick);
      scenarioSelect.value = id;
      if (localOption) { localOption.remove(); localOption = null; }
    } catch (error) { if (request === requestId) reportError(error); }
  }

  scenarioSelect.addEventListener('change', function () { selectScenario(scenarioSelect.value); });
  byId('show-names').addEventListener('change', function (event) { renderer.setNames(event.target.checked); });
  byId('play').addEventListener('click', player.toggle);
  byId('step-back').addEventListener('click', function () { player.step(-1); });
  byId('step-forward').addEventListener('click', function () { player.step(1); });
  timeline.addEventListener('input', function () { player.seek(Number(timeline.value)); eventJump.value = ''; });
  eventJump.addEventListener('change', function () { if (eventJump.value !== '') player.seek(Number(eventJump.value)); });
  byId('speeds').addEventListener('click', function (event) {
    var button = event.target.closest('[data-speed]'); if (!button) return;
    player.setSpeed(Number(button.dataset.speed));
    byId('speeds').querySelectorAll('button').forEach(function (item) {
      item.setAttribute('aria-pressed', String(item === button));
    });
  });
  document.addEventListener('keydown', function (event) {
    if (event.defaultPrevented || event.altKey || event.ctrlKey || event.metaKey || playback.disabled ||
        event.target.closest('input, select, textarea, button, a, summary, [contenteditable]')) return;
    if (![' ', 'ArrowLeft', 'ArrowRight'].includes(event.key)) return;
    event.preventDefault();
    if (event.key === ' ') player.toggle(); else player.step(event.key === 'ArrowLeft' ? -1 : 1);
  });
  document.addEventListener('visibilitychange', function () { if (document.hidden) player.pause(); });

  byId('pick-map').addEventListener('click', function () { fileInput.click(); });
  fileInput.addEventListener('change', async function () {
    var files = Array.from(fileInput.files); if (!files.length) return;
    var request = ++requestId;
    player.pause(); loading = true; playback.disabled = true; clearError(); status.textContent = 'Reading local data files…';
    try {
      var maps = files.filter(function (file) { return /\.json$/i.test(file.name); });
      var frames = files.filter(function (file) { return /\.jsonl$/i.test(file.name); });
      if (maps.length !== 1 || frames.length > 1 || maps.length + frames.length !== files.length) {
        throw new Error('Select one map.json and optionally its frames.jsonl together.');
      }
      var map = await TM.data.readMapFile(maps[0]);
      var recording = frames.length ? TM.data.createRecording(await frames[0].text(), map) : null;
      if (request !== requestId) return;
      activeId = '';
      display(map, recording, recording ? 'Local recording' : 'Local map', maps[0].name + (recording ? ' + ' + frames[0].name : ''));
      if (!localOption) { localOption = document.createElement('option'); localOption.value = ''; scenarioSelect.appendChild(localOption); }
      localOption.textContent = recording ? 'Local recording' : 'Local map';
      if (!scenarios.length) scenarioSelect.replaceChildren(localOption);
      scenarioSelect.value = '';
    } catch (error) { if (request === requestId) reportError(error); }
    finally { fileInput.value = ''; }
  });
  canvas.addEventListener('pointermove', function (event) {
    var rect = canvas.getBoundingClientRect(); pointer = { x: event.clientX - rect.left, y: event.clientY - rect.top }; updateTooltip();
  });
  canvas.addEventListener('pointerleave', function () { pointer = null; tooltip.hidden = true; });
  canvas.addEventListener('click', function (event) {
    var rect = canvas.getBoundingClientRect(); pointer = { x: event.clientX - rect.left, y: event.clientY - rect.top }; updateTooltip();
  });
  document.addEventListener('keydown', function (event) { if (event.key === 'Escape') { pointer = null; tooltip.hidden = true; } });
  new ResizeObserver(function () { renderer.render(); updateTooltip(); }).observe(canvasWrap);
  window.addEventListener('resize', renderer.render);
  function watchDensity() {
    window.matchMedia('(resolution: ' + window.devicePixelRatio + 'dppx)').addEventListener('change', function () {
      renderer.render(); watchDensity();
    }, { once: true });
  }
  watchDensity(); document.fonts.ready.then(function () { renderer.setNames(byId('show-names').checked); });

  async function start() {
    if (location.protocol === 'file:') {
      scenarioSelect.replaceChildren(new Option('Use Choose data files', ''));
      status.textContent = 'Choose map.json and frames.jsonl together from one scenario folder to replay without a server.'; return;
    }
    var request = ++requestId;
    try {
      var manifest = await TM.data.loadManifest(); scenarios = manifest.scenarios;
      scenarioSelect.replaceChildren();
      scenarios.forEach(function (scenario) { scenarioSelect.appendChild(new Option(scenario.title, scenario.id)); });
      scenarioSelect.disabled = false;
      if (request !== requestId) {
        if (localOption) scenarioSelect.appendChild(localOption);
        scenarioSelect.value = activeId; return;
      }
      var query = new URLSearchParams(location.search), requested = query.get('scenario') || TM.config.defaultScenario;
      var initial = scenarios.find(function (scenario) { return scenario.id === requested; }) || scenarios[0];
      await selectScenario(initial.id, query.has('tick') ? Number(query.get('tick')) : undefined);
    } catch (error) {
      if (request !== requestId) return;
      scenarioSelect.replaceChildren(new Option('Scenario list unavailable', '')); reportError(error);
    }
  }
  renderer.render(); start();
}());
