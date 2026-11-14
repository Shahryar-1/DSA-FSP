import { useEffect, useRef, useState } from "react";
import { createTrafficApi } from "../services/trafficApi.js";
import { SimulationSession } from "../services/SimulationSession.js";

export function useTrafficSimulation() {
  const session = useRef(null);
  const [state, setState] = useState({
    snapshot: null,
    history: [],
    connection: "connecting",
    busy: false,
    error: "",
    epoch: 0,
    driving: false,
  });
  useEffect(() => {
    const current = new SimulationSession(createTrafficApi(), setState);
    session.current = current;
    current.start();
    return () => current.close();
  }, []);
  return {
    ...state,
    act: (name, input) => session.current?.act(name, input),
    dismiss: () => session.current?.dismiss(),
  };
}
