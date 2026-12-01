// Optional local server. Run: node tools/serve.js (no packages required).
'use strict';
const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(__dirname, '..');
const port = Number(process.argv[2] || 8000);
const types = { '.html': 'text/html; charset=utf-8', '.css': 'text/css; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8', '.json': 'application/json',
  '.jsonl': 'application/x-ndjson', '.woff2': 'font/woff2', '.txt': 'text/plain; charset=utf-8' };
if (!Number.isInteger(port) || port < 1 || port > 65535) {
  console.error('Choose a port from 1 to 65535. Example: node tools/serve.js 8001');
  process.exit(1);
}
const server = http.createServer((request, response) => {
  if (!['GET', 'HEAD'].includes(request.method)) {
    response.writeHead(405, { Allow: 'GET, HEAD' }); response.end(); return;
  }
  try {
    const url = new URL(request.url, 'http://127.0.0.1');
    let file = path.resolve(root, '.' + decodeURIComponent(url.pathname));
    if (fs.statSync(file).isDirectory()) file = path.join(file, 'index.html');
    file = fs.realpathSync(file);
    const relative = path.relative(root, file);
    if (relative.startsWith('..') || path.isAbsolute(relative)) {
      response.writeHead(403); response.end('Forbidden'); return;
    }
    const stat = fs.statSync(file);
    if (!stat.isFile()) throw new Error('Not a file');
    response.writeHead(200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream',
      'Content-Length': stat.size, 'Cache-Control': 'no-store', 'X-Content-Type-Options': 'nosniff' });
    if (request.method === 'HEAD') response.end();
    else fs.createReadStream(file).on('error', function () { response.destroy(); }).pipe(response);
  } catch (error) { response.writeHead(404); response.end('Not found'); }
});
server.on('error', function (error) {
  console.error(error.code === 'EADDRINUSE' ? 'Port in use. Try: node tools/serve.js 8001' : error.message);
  process.exitCode = 1;
});
server.listen(port, '127.0.0.1', function () {
  console.log('TrafficMind: http://127.0.0.1:' + port + '\nPress Ctrl+C to stop.');
});
