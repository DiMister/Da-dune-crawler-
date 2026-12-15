const BOARD_URL = "http://192.168.4.1";

export type Direction = "forward" | "backward" | "left" | "right";

// One chain so a stop cannot pass the go that started the step.
let chain: Promise<void> = Promise.resolve();
let pending = 0;
const commandListeners = new Set<() => void>();

function emitCommands(): void {
  for (const listener of commandListeners) listener();
}

export function subscribeCommands(listener: () => void): () => void {
  commandListeners.add(listener);
  return () => {
    commandListeners.delete(listener);
  };
}

export function commandPending(): number {
  return pending;
}

function enqueue(task: () => Promise<void>): void {
  pending += 1;
  emitCommands();
  const run = async () => {
    try {
      await task();
    } finally {
      pending -= 1;
      emitCommands();
    }
  };
  chain = chain.then(run, run);
}

async function getCmd(query: string): Promise<void> {
  try {
    await fetch(`${BOARD_URL}/cmd?${query}`);
  } catch {
    // The board may be unreachable. Keep the chain moving so a later stop still sends.
  }
}

export function sendGo(direction: Direction): void {
  enqueue(() => getCmd(`go=${direction}`));
}

export function sendStop(): void {
  enqueue(() => getCmd("stop=1"));
}

export function sendPose(pose: string): void {
  enqueue(() => getCmd(`pose=${encodeURIComponent(pose)}`));
}

// Unknown query args do not write currentCommand. The board answers 400 Bad Args.
export async function probeBoard(signal: AbortSignal): Promise<boolean> {
  const response = await fetch(`${BOARD_URL}/cmd?ping=1`, { signal });
  if (response.status !== 400) return false;
  return (await response.text()) === "Bad Args";
}
