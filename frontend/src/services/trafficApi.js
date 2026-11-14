import { validateSnapshot } from "../utils/snapshot.js";

export class ApiError extends Error {
  constructor(message, status = 0) {
    super(message);
    this.status = status;
  }
}
export function createTrafficApi(base = "/api", fetcher = fetch) {
  async function request(path, body, signal) {
    const controller = new AbortController();
    const abort = () => controller.abort();
    if (signal?.aborted) abort();
    signal?.addEventListener("abort", abort, { once: true });
    const timer = setTimeout(abort, 6000);
    try {
      const response = await fetcher(base + path, {
        method: body === undefined ? "GET" : "POST",
        cache: "no-store",
        signal: controller.signal,
        ...(body === undefined
          ? {}
          : {
              headers: { "Content-Type": "application/json" },
              body: JSON.stringify(body),
            }),
      });
      let data;
      try {
        data = await response.json();
      } catch {
        throw new ApiError(
          "Backend returned an unreadable response. Check that the C++ server is running.",
          response.status,
        );
      }
      if (!response.ok)
        throw new ApiError(
          data?.error?.message ||
            `Backend request failed (${response.status}).`,
          response.status,
        );
      return data;
    } catch (error) {
      if (error instanceof ApiError) throw error;
      throw new ApiError(
        controller.signal.aborted
          ? "Request timed out or was cancelled. Its outcome may be unknown; refresh before retrying."
          : "Cannot reach the C++ backend. Start trafficmind.exe --server on port 8080.",
      );
    } finally {
      clearTimeout(timer);
      signal?.removeEventListener("abort", abort);
    }
  }
  return {
    getState: async (signal) =>
      validateSnapshot(await request("/state", undefined, signal)),
    command: async (name, signal) => {
      if (
        !["start", "pause", "resume", "stop", "step", "tick", "reset"].includes(
          name,
        )
      )
        throw new ApiError("Unknown simulation command.");
      return validateSnapshot(await request(`/simulation/${name}`, {}, signal));
    },
    createVehicle: async (input, emergency, ids, signal) => {
      if (
        !ids.includes(input.source) ||
        !ids.includes(input.destination) ||
        !(
          emergency
            ? ["AMBULANCE", "FIRE_TRUCK"]
            : ["NORMAL", "AMBULANCE", "FIRE_TRUCK"]
        ).includes(input.type)
      ) {
        throw new ApiError(
          "Choose a valid vehicle type, source and destination.",
          400,
        );
      }
      const result = await request(
        emergency ? "/emergency" : "/vehicles",
        input,
        signal,
      );
      if (
        !Number.isInteger(result?.vehicleId) ||
        result.vehicleId < 1 ||
        !Number.isInteger(result.currentTick)
      ) {
        throw new ApiError(
          "Invalid creation response. Refresh before retrying.",
        );
      }
      return result;
    },
  };
}
