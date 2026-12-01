(function () {
  'use strict';
  var TM = window.TrafficMind;

  function create(onRender, onError) {
    var recording = null, time = 0, speed = 10, playing = false;
    var request = 0, lastNow = 0, boundaryNow = -Infinity, lastIndex = -1;
    var reduced = window.matchMedia('(prefers-reduced-motion: reduce)');

    function state() { return { time: time, speed: speed, playing: playing, recording: recording }; }
    function render(now) {
      if (!recording) { onRender(null, state()); return; }
      var index = recording.indexAt(time);
      if (index !== lastIndex) { boundaryNow = playing ? now : -Infinity; lastIndex = index; }
      var current = recording.get(index), next = recording.get(Math.min(index + 1, recording.count - 1));
      var previous = recording.get(Math.max(0, index - 1));
      var alpha = next.tick === current.tick ? 0 : (time - current.tick) / (next.tick - current.tick);
      onRender({ current: current, next: next, previous: previous, index: index, alpha: alpha,
        fade: playing && !reduced.matches ? Math.min(1, Math.max(0, (now - boundaryNow) / 150)) : 1 }, state());
    }
    function safeRender(now) {
      try { render(now); }
      catch (error) { playing = false; cancelAnimationFrame(request); onError(error); }
    }
    function loop(now) {
      if (!playing) return;
      time = Math.min(recording.lastTick, time + Math.max(0, now - lastNow) / 1000 * speed);
      lastNow = now;
      if (time >= recording.lastTick) playing = false;
      safeRender(now);
      if (playing) request = requestAnimationFrame(loop);
    }
    function pause() {
      if (playing) {
        time = Math.min(recording.lastTick, time + Math.max(0, performance.now() - lastNow) / 1000 * speed);
      }
      playing = false; cancelAnimationFrame(request); boundaryNow = -Infinity;
      safeRender(performance.now());
    }
    function seek(tick) {
      if (!recording) return;
      playing = false; cancelAnimationFrame(request);
      time = Math.max(recording.firstTick, Math.min(recording.lastTick, Number(tick)));
      if (!Number.isFinite(time)) time = recording.firstTick;
      boundaryNow = -Infinity; safeRender(performance.now());
    }
    function play() {
      if (!recording || playing || recording.count < 2) return;
      if (time >= recording.lastTick) time = recording.firstTick;
      lastIndex = recording.indexAt(time); boundaryNow = -Infinity;
      playing = true; lastNow = performance.now();
      safeRender(lastNow);
      if (playing) request = requestAnimationFrame(loop);
    }
    function setSpeed(value) {
      if (![1, 5, 10, 20, 50].includes(value)) return;
      var resume = playing;
      pause(); speed = value;
      if (resume) play(); else safeRender(performance.now());
    }
    return {
      state: state, play: play, pause: pause, seek: seek, setSpeed: setSpeed,
      toggle: function () { if (playing) pause(); else play(); },
      refresh: function () { safeRender(performance.now()); },
      step: function (direction) {
        if (!recording) return;
        var index = recording.indexAt(time);
        // A back-step from between frames goes to the preceding saved frame.
        var target = direction < 0 && time > recording.ticks[index] ? index : index + direction;
        seek(recording.ticks[Math.max(0, Math.min(recording.count - 1, target))]);
      },
      load: function (next) {
        cancelAnimationFrame(request); playing = false; recording = next;
        time = next ? next.firstTick : 0; lastIndex = -1; boundaryNow = -Infinity;
        safeRender(performance.now());
      }
    };
  }
  TM.player = { create: create };
}());
