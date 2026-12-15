import { useRef, useState, type PointerEvent } from "react";
import { sendGo, sendStop, type Direction } from "./robot.ts";

const DIRECTIONS: { id: Direction; label: string }[] = [
  { id: "forward", label: "Forward" },
  { id: "left", label: "Left" },
  { id: "right", label: "Right" },
  { id: "backward", label: "Back" },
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
    <div className="pad" role="group" aria-label="Drive">
      {DIRECTIONS.map((direction) => (
        <button
          key={direction.id}
          type="button"
          className={`pad-button pad-${direction.id}${held === direction.id ? " is-held" : ""}`}
          aria-pressed={held === direction.id}
          onPointerDown={(event) => beginHold(direction.id, event)}
          onPointerUp={endHold}
          onPointerCancel={endHold}
          onPointerLeave={endHold}
          onLostPointerCapture={endHold}
          onContextMenu={(event) => event.preventDefault()}
        >
          {direction.label}
        </button>
      ))}
    </div>
  );
}
