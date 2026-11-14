import { spawn } from "node:child_process";
import { createServer } from "node:net";
import { fileURLToPath } from "node:url";
import path from "node:path";
const root = fileURLToPath(new URL("../../", import.meta.url));
export async function startServers() {
  for (const port of [8080, 5500])
    await new Promise((resolve, reject) => {
      const server = createServer();
      server.once("error", () =>
        reject(
          new Error(
            `Port ${port} is occupied. Stop its server before starting this owned test session.`,
          ),
        ),
      );
      server.listen(port, "127.0.0.1", () => server.close(resolve));
    });
  const children = [];
  const stop = () => children.forEach((child) => child.kill());
  try {
    const backend = spawn(
      path.join(root, "build", "trafficmind.exe"),
      ["--server"],
      {
        cwd: root,
        windowsHide: true,
        env: {
          ...process.env,
          PATH: "C:/msys64/ucrt64/bin;" + process.env.PATH,
        },
        stdio: ["ignore", "pipe", "pipe"],
      },
    );
    children.push(backend);
    const vite = spawn(
      process.execPath,
      [path.join(root, "frontend", "node_modules", "vite", "bin", "vite.js")],
      {
        cwd: path.join(root, "frontend"),
        windowsHide: true,
        stdio: ["ignore", "pipe", "pipe"],
      },
    );
    children.push(vite);
    let failure;
    for (const child of children) {
      child.on("error", (error) => (failure = error));
      child.stderr.on("data", (data) => process.stderr.write(data));
    }
    for (let attempt = 0; attempt < 80; attempt++) {
      if (failure) throw failure;
      if (children.some((child) => child.exitCode !== null))
        throw new Error("A local server exited during startup.");
      try {
        const response = await fetch("http://127.0.0.1:5500/api/health");
        if (response.ok && (await response.json()).status === "ok")
          return { stop, backend, vite };
      } catch {}
      await new Promise((resolve) => setTimeout(resolve, 100));
    }
    throw new Error("Local server startup timed out.");
  } catch (error) {
    stop();
    throw error;
  }
}
