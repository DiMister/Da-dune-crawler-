import { useRef, useState, type PointerEvent } from "react";
import { sendGo, sendStop, type Direction } from "./robot.ts";

const DIRECTIONS: { id: Direction; label: string; cmd: string }[] = [
  { id: "forward", label: "Forward", cmd: "ADV" },
  { id: "left", label: "Left", cmd: "PORT" },
  { id: "right", label: "Right", cmd: "STBD" },
  { id: "backward", label: "Back", cmd: "REV" },
];

type DrivePadProps = {
  onHoldingChange: (holding: boolean) => void;
};

export default function DrivePad({ onHoldingChange }: DrivePadProps) {
  const heldRef = useRef<Direction | null>(null);
  const pointerIdRef = useRef<number | null>(null);
  const [held, setHeld] = useState<Direction | null>(null);

  function beginHold(direction: Direction, event: PointerEvent<HTMLButtonElement>) {
    if (event.button !== 0) return;
    if (heldRef.current) return;
    event.preventDefault();
    heldRef.current = direction;
    pointerIdRef.current = event.pointerId;
    setHeld(direction);
    onHoldingChange(true);
    try {
      event.currentTarget.setPointerCapture(event.pointerId);
    } catch {
      // A pointer the browser will not capture still stops on release or leave.
    }
    sendGo(direction);
  }

  function endHold(event: PointerEvent<HTMLButtonElement>) {
    if (heldRef.current === null) return;
    if (event.pointerId !== pointerIdRef.current) return;
    heldRef.current = null;
    pointerIdRef.current = null;
    setHeld(null);
    onHoldingChange(false);
    const target = event.currentTarget;
    if (target.hasPointerCapture(event.pointerId)) {
      target.releasePointerCapture(event.pointerId);
    }
    sendStop();
  }

  return (
    <section className="motive">
      <div className="motive-bar">
        <h2>// MOTIVE</h2>
      </div>
      <div className="pad" role="group" aria-label="Drive">
        {DIRECTIONS.map((direction) => (
          <button
            key={direction.id}
            type="button"
            className={`pad-button control pad-${direction.id}${held === direction.id ? " is-held" : ""}`}
            aria-label={direction.label}
            aria-pressed={held === direction.id}
            onPointerDown={(event) => beginHold(direction.id, event)}
            onPointerUp={endHold}
            onPointerCancel={endHold}
            onPointerLeave={endHold}
            onLostPointerCapture={endHold}
            onContextMenu={(event) => event.preventDefault()}
          >
            <span className="cmd" aria-hidden="true">
              {direction.cmd}
            </span>
          </button>
        ))}
      </div>
    </section>
  );
}
