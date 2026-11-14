// Test infrastructure only; no application frontend or external dependencies.
const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const {spawn} = require('node:child_process');
const root = path.resolve(__dirname, '..');
const page = fs.readFileSync(path.join(__dirname, 'BrowserSmoke.html'));
const listeners = [];
let child;
let stopping = false;
function stop() {
  if (stopping) return;
  stopping = true;
  if (child) child.kill();
  for (const listener of listeners) listener.close();
  setTimeout(() => process.exit(0), 200);
}
async function ensureFree(port) {
  await new Promise((resolve, reject) => {
    const probe = require('node:net').createServer();
    probe.once('error', reject);
    probe.listen(port, '127.0.0.1', () => probe.close(resolve));
  });
}
(async () => {
  for (const port of [8080, 5500, 5501]) await ensureFree(port);
  child = spawn(path.join(root, 'build', 'trafficmind.exe'), ['--server'], {
    cwd:root, windowsHide:true,
    env:{...process.env, PATH:'C:/msys64/ucrt64/bin;' + process.env.PATH}, stdio:['ignore','pipe','pipe']
  });
  child.stdout.pipe(process.stdout); child.stderr.pipe(process.stderr);
  child.once('error', error => { console.error(error); stop(); });
  child.once('exit', () => { if (!stopping) stop(); });
  for (const port of [5500, 5501]) {
    const listener = http.createServer((req, res) => {
      if (req.method === 'GET' && req.url === '/shutdown') { res.end('Stopped'); stop(); return; }
      if (req.method === 'GET' && req.url === '/') {
        res.writeHead(200, {'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store'}); res.end(page); return;
      }
      if (req.method === 'POST' && req.url === '/result') {
        let text = '';
        req.on('data', chunk => { text += chunk; if (text.length > 32768) req.destroy(); });
        req.on('end', () => {
          try {
            const result = JSON.parse(text);
            fs.writeFileSync(path.join(root, 'build', `browser_smoke_${port}.json`), JSON.stringify(result, null, 2));
            res.end('Recorded');
          } catch { res.writeHead(400); res.end('Invalid result'); }
        });
        return;
      }
      res.writeHead(404); res.end('Not found');
    });
    listeners.push(listener);
    listener.on('error', error => { console.error(error); stop(); });
    listener.listen(port, '127.0.0.1', () => console.log(`Browser test: http://127.0.0.1:${port}`));
  }
  setTimeout(stop, 10 * 60 * 1000); // Never leave a test listener indefinitely.
})().catch(error => { console.error(error); stop(); });
