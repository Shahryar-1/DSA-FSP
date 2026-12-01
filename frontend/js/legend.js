(function () {
  'use strict';
  var ink = '#121212', blue = '#4A9BFF';
  function svg(body) { return '<svg viewBox="0 0 34 34" width="30" height="30" aria-hidden="true">' + body + '</svg>'; }
  function circle(radius, fill) { return '<circle cx="17" cy="17" r="' + radius + '" fill="' + fill + '" stroke="' + ink + '" stroke-width="1.6"/>'; }
  function ring() { return '<circle cx="17" cy="17" r="14" fill="none" stroke="' + blue + '" stroke-width="1.5" stroke-dasharray="3 3"/>'; }
  function lamp(color, priority) { return (priority ? ring() : '') + circle(7, ink) + '<circle cx="17" cy="17" r="4" fill="' + color + '"/>'; }
  var entries = [
    ['Car', circle(5, '#FFFFFF')],
    ['Ambulance', ring() + circle(10, blue) + '<path d="M12 17h10M17 12v10" stroke="white" stroke-width="2.4"/>'],
    ['Fire truck', '<path d="M17 7l10 18H7z" fill="' + blue + '" stroke="' + ink + '" stroke-width="2"/>'],
    ['Police car', '<path d="M17 7l10 10-10 10L7 17z" fill="' + blue + '" stroke="' + ink + '" stroke-width="2"/>'],
    ['Signal go', lamp('#4ADE80')], ['Signal stop', lamp('#FF3B30')], ['Priority signal', lamp(blue, true)],
    ['Priority corridor', '<path d="M3 17h28" stroke="' + blue + '" stroke-width="3.5" stroke-dasharray="2 7" stroke-linecap="round"/>'],
    ['Free', '#3DB54A'], ['Moderate', '#FFD93B'], ['Heavy', '#FF8A3D'], ['Jammed', '#E5352B'],
    ['Closed road', '<path d="M2 17h30M12 12l10 10m0-10L12 22" stroke="' + ink + '" stroke-width="2" stroke-dasharray="4 7"/>']
  ];
  var list = document.createElement('ul');
  entries.forEach(function (entry) {
    var item = document.createElement('li'), art = entry[1];
    if (art[0] === '#') art = '<rect x="5" y="11" width="24" height="12" fill="' + art + '" stroke="' + ink + '" stroke-width="1.5"/>';
    item.innerHTML = svg(art);
    item.appendChild(document.createTextNode(entry[0])); list.appendChild(item);
  });
  document.getElementById('legend').appendChild(list);
}());
