import { POSES, type PoseName } from "./poses.ts";

type PoseSlotsProps = {
  slots: PoseName[];
  editing: boolean;
  holding: boolean;
  onToggleEdit: () => void;
  onAssign: (index: number, pose: PoseName) => void;
  onFire: (pose: PoseName) => void;
};

export default function PoseSlots({
  slots,
  editing,
  holding,
  onToggleEdit,
  onAssign,
  onFire,
}: PoseSlotsProps) {
  return (
    <section className="slots" aria-label="Pose slots">
      <div className="slots-bar">
        <h2>// CANTICLES</h2>
        <button
          type="button"
          className={`edit-button control${editing ? " is-editing" : ""}`}
          onClick={onToggleEdit}
          aria-label={editing ? "Done" : "Edit slots"}
        >
          {editing ? "SEAL" : "REBIND"}
        </button>
      </div>
      <div className="slot-row">
        {slots.map((pose, index) => {
          const choices = POSES.filter((name) => name === pose || !slots.includes(name));
          const code = String(index + 1).padStart(2, "0");
          if (editing) {
            return (
              <label key={index} className="slot">
                <span className="slot-label">{code}</span>
                <select
                  aria-label={`Slot ${index + 1}`}
                  value={pose}
                  onChange={(event) => onAssign(index, event.target.value as PoseName)}
                >
                  {choices.map((name) => (
                    <option key={name} value={name}>
                      {name}
                    </option>
                  ))}
                </select>
              </label>
            );
          }
          return (
            <button
              key={index}
              type="button"
              className="slot-button control"
              disabled={holding}
              onClick={() => onFire(pose)}
            >
              <span className="slot-index">{code}</span>
              <span className="slot-name">{pose}</span>
            </button>
          );
        })}
      </div>
    </section>
  );
}
