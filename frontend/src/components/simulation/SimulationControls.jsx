import { Play, Pause, SkipForward, RotateCcw } from "lucide-react";
export default function SimulationControls({ model }) {
  const status = model.snapshot?.simulation.status;
  const waitingForDriver = status === "RUNNING" && !model.driving;
  const action = waitingForDriver
    ? "drive"
    : status === "PAUSED"
      ? "resume"
      : status === "RUNNING"
        ? "pause"
        : "start";
  const label = waitingForDriver
    ? "Continue"
    : status === "PAUSED"
      ? "Resume"
      : status === "RUNNING"
        ? "Pause"
        : "Start";
  const Icon = action === "pause" ? Pause : Play;
  const disabled = model.connection !== "online" || model.busy;
  return (
    <div className="controls">
      <div className="control-buttons">
        <button
          className="primary"
          disabled={disabled}
          onClick={() => model.act(action)}
        >
          <Icon size={18} />
          {label}
        </button>
        <button disabled={disabled} onClick={() => model.act("step")}>
          <SkipForward size={18} />
          Step
        </button>
        <button
          className="reset"
          disabled={disabled}
          onClick={() => model.act("reset")}
        >
          <RotateCcw size={17} />
          Reset
        </button>
      </div>
      <span className="control-note">1 tick / second</span>
    </div>
  );
}
