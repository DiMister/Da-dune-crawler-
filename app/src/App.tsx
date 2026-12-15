import { useEffect, useRef, useState, useSyncExternalStore, type CSSProperties } from "react";
import DrivePad from "./DrivePad.tsx";
import PoseSlots from "./PoseSlots.tsx";
import StartScreen from "./StartScreen.tsx";
import { loadSlots, saveSlots, type PoseName } from "./poses.ts";
import { startCogSpin, stopCogAtTooth } from "./cogMotion.ts";
import { commandPending, probeBoard, sendPose, subscribeCommands } from "./robot.ts";

// Set true to preview the "connected" UI without a board on the network.
const PREVIEW_CONNECTED = false;

const LINK_INTERVAL_MS = 8000;
const LINK_TIMEOUT_MS = 2000;
// The sweep keeps running after a fast probe so the rite is visible.
const LINK_SCAN_MS = 2600;

const linkScanStyle = { "--scan": `${LINK_SCAN_MS}ms` } as CSSProperties;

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
  const [phase, setPhase] = useState<"start" | "drive">("start");
  const [slots, setSlots] = useState(loadSlots);
  const [editing, setEditing] = useState(false);
  const [holding, setHolding] = useState(false);
  const [link, setLink] = useState<LinkStatus>(PREVIEW_CONNECTED ? "connected" : "checking");
  const [scanning, setScanning] = useState(!PREVIEW_CONNECTED);
  const [scan, setScan] = useState(1);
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
    if (PREVIEW_CONNECTED) return;

    let attempt = new AbortController();
    let generation = 0;
    let interval = 0;
    let tail = 0;
    let stopped = false;
    const reduce = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

    async function run() {
      const id = ++generation;
      window.clearTimeout(tail);
      setScan(id);
      setScanning(true);
      attempt.abort();
      const current = new AbortController();
      attempt = current;
      const started = performance.now();
      const timeout = window.setTimeout(() => current.abort(), LINK_TIMEOUT_MS);
      try {
        const live = await probeBoard(current.signal);
        if (!stopped && id === generation) setLink(live ? "connected" : "disconnected");
      } catch {
        if (!stopped && id === generation) setLink("disconnected");
      } finally {
        window.clearTimeout(timeout);
        const elapsed = performance.now() - started;
        const wait = reduce ? 0 : Math.max(0, LINK_SCAN_MS - elapsed);
        tail = window.setTimeout(() => {
          if (!stopped && id === generation) setScanning(false);
        }, wait);
      }
    }

    void run();
    interval = window.setInterval(() => void run(), LINK_INTERVAL_MS);

    return () => {
      stopped = true;
      window.clearInterval(interval);
      window.clearTimeout(tail);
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
      {phase === "start" ? (
        <StartScreen link={link} onEngage={() => setPhase("drive")} />
      ) : (
        <>
          <div className="link-shell">
            <div
              className={`link link-${link}${scanning ? " is-scanning" : ""}`}
              role="status"
              aria-label={LINK_PLAIN[link]}
              style={linkScanStyle}
            >
              <span key={scan} className="link-beam" aria-hidden="true" />
              <div className="link-head">
                <span className="link-kicker" aria-hidden="true">
                  // NOOSPHERE
                </span>
                <span className="link-phase" aria-hidden="true">
                  {scanning ? "SEEK" : link === "connected" ? "HYMN" : "STILL"}
                </span>
                <span className="link-ticks" aria-hidden="true">
                  <span />
                  <span />
                  <span />
                  <span />
                  <span />
                </span>
              </div>
              <p className="link-read" aria-hidden="true">
                {LINK_CANT[link]}
              </p>
              <div className="link-track" aria-hidden="true" />
            </div>
            <span className="corner-slash" aria-hidden="true" />
          </div>
          <PoseSlots
            slots={slots}
            editing={editing}
            holding={holding}
            onToggleEdit={() => setEditing((value) => !value)}
            onAssign={onAssign}
            onFire={onFire}
          />
          <DrivePad onHoldingChange={onHoldingChange} />
        </>
      )}
    </main>
  );
}
