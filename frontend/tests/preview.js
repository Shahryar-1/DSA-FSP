import { startServers } from "./localServers.js";
const servers = await startServers();
console.log("TrafficMind preview ready: http://127.0.0.1:5500");
process.on("SIGINT", () => {
  servers.stop();
  process.exit(0);
});
process.on("SIGTERM", () => {
  servers.stop();
  process.exit(0);
});
setTimeout(
  () => {
    servers.stop();
    process.exit(0);
  },
  60 * 60 * 1000,
);
