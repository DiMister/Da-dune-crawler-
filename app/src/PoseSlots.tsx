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
        <h2>Poses</h2>
        <button type="button" className="edit-button" onClick={onToggleEdit}>
          {editing ? "Done" : "Edit slots"}
        </button>
      </div>
      <div className="slot-row">
        {slots.map((pose, index) => {
          const choices = POSES.filter((name) => name === pose || !slots.includes(name));
          if (editing) {
            return (
              <label key={index} className="slot">
                <span className="slot-label">Slot {index + 1}</span>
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
              className="slot-button"
              disabled={holding}
              onClick={() => onFire(pose)}
            >
              {pose}
            </button>
          );
        })}
      </div>
    </section>
  );
}
