import { recordHistory, resetDetected } from "../utils/snapshot.js";

// One serialized request stream for commands, polling, and automatic ticks.
// Mutations are never retried: a timeout can mean the server already applied one.
export class SimulationSession {
  constructor(api, notify, delay = 1000) {
    this.api = api;
    this.notify = notify;
    this.delay = delay;
    this.view = {
      snapshot: null,
      history: [],
      connection: "connecting",
      busy: false,
      error: "",
      epoch: 0,
      driving: false,
    };
    this.tail = Promise.resolve();
    this.generation = 0;
    this.closed = false;
    this.abort = new AbortController();
  }
  publish(patch) {
    if (!this.closed) {
      this.view = { ...this.view, ...patch };
      this.notify(this.view);
    }
  }
  accept(snapshot, reset = false) {
    const clear =
      reset ||
      this.view.connection !== "online" ||
      resetDetected(this.view.snapshot, snapshot);
    this.publish({
      snapshot,
      connection: "online",
      history: recordHistory(this.view.history, snapshot, clear),
      epoch: this.view.epoch + (clear ? 1 : 0),
      ...(this.view.connection === "offline" ? { error: "" } : {}),
    });
  }
  fail(error) {
    const offline = !error.status || error.status >= 500;
    this.publish({
      error: error.message,
      driving: false,
      ...(offline ? { connection: "offline" } : {}),
    });
  }
  enqueue(work) {
    const result = this.tail.then(() => {
      if (!this.closed) return work();
    });
    this.tail = result.catch(() => {});
    return result;
  }
  async start() {
    await this.refresh();
    this.schedule();
  }
  refresh() {
    return this.enqueue(async () => {
      try {
        this.accept(await this.api.getState(this.abort.signal));
      } catch (e) {
        this.fail(e);
      }
    });
  }
  schedule() {
    clearTimeout(this.timer);
    if (this.closed) return;
    const generation = this.generation;
    this.timer = setTimeout(async () => {
      await this.enqueue(async () => {
        if (generation !== this.generation) return;
        try {
          const ticking =
            this.view.driving &&
            this.view.connection === "online" &&
            this.view.snapshot?.simulation.status === "RUNNING";
          this.accept(
            await (ticking
              ? this.api.command("tick", this.abort.signal)
              : this.api.getState(this.abort.signal)),
          );
        } catch (e) {
          this.fail(e);
        }
      });
      if (generation === this.generation) this.schedule();
    }, this.delay);
  }
  async act(name, input) {
    if (this.closed || this.view.busy || this.view.connection !== "online")
      return null;
    ++this.generation;
    clearTimeout(this.timer);
    if (["pause", "stop", "reset"].includes(name))
      this.publish({ driving: false });
    this.publish({ busy: true, error: "" });
    try {
      return await this.enqueue(async () => {
        if (name === "drive") {
          this.publish({ driving: true });
          return true;
        }
        if (name === "vehicle" || name === "emergency") {
          const result = await this.api.createVehicle(
            input,
            name === "emergency",
            this.view.snapshot.intersections.map((i) => i.id),
            this.abort.signal,
          );
          this.accept(await this.api.getState(this.abort.signal));
          return result;
        }
        this.accept(
          await this.api.command(name, this.abort.signal),
          name === "reset",
        );
        if (name === "start" || name === "resume")
          this.publish({ driving: true });
        return true;
      });
    } catch (e) {
      this.fail(e);
      return null;
    } finally {
      this.publish({ busy: false });
      this.schedule();
    }
  }
  dismiss() {
    this.publish({ error: "" });
  }
  close() {
    this.closed = true;
    ++this.generation;
    clearTimeout(this.timer);
    this.abort.abort();
  }
}
