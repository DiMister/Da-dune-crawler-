export const POSES = [
  "rest",
  "stand",
  "wave",
  "dance",
  "swim",
  "point",
  "pushup",
  "bow",
  "cute",
  "freaky",
  "worm",
  "shake",
  "shrug",
  "dead",
  "crab",
] as const;

export type PoseName = (typeof POSES)[number];

export const DEFAULT_SLOTS: readonly PoseName[] = ["stand", "wave", "dance", "bow"];

const SLOTS_KEY = "sesame-pose-slots";

function isPoseName(value: unknown): value is PoseName {
  return typeof value === "string" && (POSES as readonly string[]).includes(value);
}

export function loadSlots(): PoseName[] {
  try {
    const raw = localStorage.getItem(SLOTS_KEY);
    if (!raw) return [...DEFAULT_SLOTS];
    const parsed: unknown = JSON.parse(raw);
    if (!Array.isArray(parsed) || parsed.length !== 4) return [...DEFAULT_SLOTS];
    if (!parsed.every(isPoseName)) return [...DEFAULT_SLOTS];
    if (new Set(parsed).size !== 4) return [...DEFAULT_SLOTS];
    return [...parsed];
  } catch {
    return [...DEFAULT_SLOTS];
  }
}

export function saveSlots(slots: readonly PoseName[]): void {
  try {
    localStorage.setItem(SLOTS_KEY, JSON.stringify(slots));
  } catch {
    // Privacy mode can block storage. The slots still work for this session.
  }
}
