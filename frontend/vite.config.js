import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";

// Preserve the allowed browser Origin; change only Host for the strict C++ server.
const local = {
  host: "127.0.0.1",
  port: 5500,
  strictPort: true,
  proxy: { "/api": { target: "http://127.0.0.1:8080", changeOrigin: true } },
};
export default defineConfig({
  plugins: [react()],
  server: local,
  preview: local,
});
