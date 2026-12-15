const SPIN_MS = 2000;
const TOOTH_DEG = 45;
const ALIGN_EPS = 0.75;
let motion = 0;

function rotationDegrees(transform: string): number {
  if (!transform || transform === "none") return 0;
  const matrix = new DOMMatrix(transform);
  let degrees = (Math.atan2(matrix.b, matrix.a) * 180) / Math.PI;
  if (degrees < 0) degrees += 360;
  return degrees;
}

function nextTooth(angle: number): number {
  const remainder = ((angle % TOOTH_DEG) + TOOTH_DEG) % TOOTH_DEG;
  if (remainder <= ALIGN_EPS) return angle - remainder;
  return angle + (TOOTH_DEG - remainder);
}

export function startCogSpin(el: HTMLElement): void {
  el.dataset.cog = String(++motion);
  const angle = rotationDegrees(getComputedStyle(el).transform);
  for (const anim of el.getAnimations()) anim.cancel();
  el.style.transform = `rotate(${angle}deg)`;
  const spin = el.animate(
    [{ transform: `rotate(${angle}deg)` }, { transform: `rotate(${angle + 360}deg)` }],
    { duration: SPIN_MS, iterations: Infinity, easing: "linear" },
  );
  spin.id = "cog-spin";
}

export function stopCogAtTooth(el: HTMLElement): void {
  const token = String(++motion);
  el.dataset.cog = token;
  const angle = rotationDegrees(getComputedStyle(el).transform);
  for (const anim of el.getAnimations()) anim.cancel();
  const target = nextTooth(angle);
  const resting = ((target % 360) + 360) % 360;
  const delta = target - angle;
  if (delta < 0.5) {
    el.style.transform = `rotate(${resting}deg)`;
    return;
  }
  const settle = el.animate(
    [{ transform: `rotate(${angle}deg)` }, { transform: `rotate(${target}deg)` }],
    { duration: (delta / 360) * SPIN_MS, easing: "linear", fill: "forwards" },
  );
  settle.id = "cog-settle";
  settle.onfinish = () => {
    if (el.dataset.cog !== token) return;
    el.style.transform = `rotate(${resting}deg)`;
  };
}
