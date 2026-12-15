import { useEffect, useRef, useState, useSyncExternalStore } from "react";
import DrivePad from "./DrivePad.tsx";
import PoseSlots from "./PoseSlots.tsx";
import { loadSlots, saveSlots, type PoseName } from "./poses.ts";
import { startCogSpin, stopCogAtTooth } from "./cogMotion.ts";
import { commandPending, probeBoard, sendPose, subscribeCommands } from "./robot.ts";

const LINK_INTERVAL_MS = 3000;
const LINK_TIMEOUT_MS = 2000;

type LinkStatus = "checking" | "connected" | "disconnected";

const LINK_PLAIN: Record<LinkStatus, string> = {
  checking: "Checking",
  connected: "Connected",
  disconnected: "Not connected",
};

const LINK_CANT: Record<LinkStatus, string> = {
  checking: "RITE :: QUERY",
  connected: "SPIRIT :: AWAKE",
  disconnected: "SPIRIT :: SILENT",
};

export default function App() {
  const [slots, setSlots] = useState(loadSlots);
  const [editing, setEditing] = useState(false);
  const [holding, setHolding] = useState(false);
  const [link, setLink] = useState<LinkStatus>("checking");
  const pending = useSyncExternalStore(subscribeCommands, commandPending, () => 0);
  const holdingRef = useRef(false);
  const markRef = useRef<HTMLImageElement>(null);
  const fieldRef = useRef<HTMLImageElement>(null);
  const turning = holding || pending > 0;

  useEffect(() => {
    if (window.matchMedia("(prefers-reduced-motion: reduce)").matches) return;
    const nodes = [markRef.current, fieldRef.current];
    for (const el of nodes) {
      if (!el) continue;
      if (turning) startCogSpin(el);
      else stopCogAtTooth(el);
    }
  }, [turning]);

  useEffect(() => {
    let attempt = new AbortController();
    let generation = 0;
    let interval = 0;
    let stopped = false;

    async function run() {
      const id = ++generation;
      attempt.abort();
      const current = new AbortController();
      attempt = current;
      const timeout = window.setTimeout(() => current.abort(), LINK_TIMEOUT_MS);
      try {
        const live = await probeBoard(current.signal);
        if (!stopped && id === generation) setLink(live ? "connected" : "disconnected");
      } catch {
        if (!stopped && id === generation) setLink("disconnected");
      } finally {
        window.clearTimeout(timeout);
      }
    }

    void run();
    interval = window.setInterval(() => void run(), LINK_INTERVAL_MS);

    return () => {
      stopped = true;
      window.clearInterval(interval);
      attempt.abort();
    };
  }, []);

  useEffect(() => {
    saveSlots(slots);
  }, [slots]);

  function onHoldingChange(next: boolean) {
    holdingRef.current = next;
    setHolding(next);
  }

  function onAssign(index: number, pose: PoseName) {
    setSlots((current) => {
      if (current.some((name, slot) => slot !== index && name === pose)) return current;
      const next = current.slice() as PoseName[];
      next[index] = pose;
      return next;
    });
  }

  function onFire(pose: PoseName) {
    if (holdingRef.current) return;
    sendPose(pose);
  }

  return (
    <main className="app">
      <div className="cog-field" aria-hidden="true">
        <img ref={fieldRef} src="/cog.svg" alt="" />
      </div>
      <header className="sysbar">
        <img
          ref={markRef}
          className="cog"
          src="/cog.svg"
          alt=""
          width="28"
          height="28"
        />
        <p className="sysbar-path">SKORPIUS.DISINTEGRATOR//</p>
        <h1>Vox Mortis</h1>
        <p className="sysbar-stamp">
          <span>PTRN</span>
          <span>SKR-01</span>
        </p>
      </header>
      <p className={`link link-${link}`} role="status" aria-label={LINK_PLAIN[link]}>
        <span className="link-dot" aria-hidden="true" />
        <span aria-hidden="true">{LINK_CANT[link]}</span>
      </p>
      <PoseSlots
        slots={slots}
        editing={editing}
        holding={holding}
        onToggleEdit={() => setEditing((value) => !value)}
        onAssign={onAssign}
        onFire={onFire}
      />
      <DrivePad onHoldingChange={onHoldingChange} />
    </main>
  );
}
