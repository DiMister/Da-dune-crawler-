import { loadSlots, POSES } from "./poses.ts";

export type LinkReading = "checking" | "connected" | "disconnected";

export type SpiritWord = "AWAKE" | "SILENT";

export type TypeStep =
  | { op: "text"; text: string; block?: boolean }
  | { op: "insignia-line"; text: string }
  | { op: "pause"; ms: number }
  | { op: "wait-spirit" }
  | { op: "spirit-word" }
  | { op: "spirit-coda" };

// Cog-skull at the top of the well. Columns are the drawing; do not reflow them.
export const INSIGNIA = [
  '                            ######',
  '                            ###########',
  '                            ##############',
  '                            ################',
  '                            ##################',
  '                            ####################',
  '                         ########################',
  '                         ####  ###################',
  '                         ####  ####################',
  '               ###       ####  ######################',
  '             ######      ####  ########  #############',
  '            ########  #######  ########    ############',
  '            #################      ###      ###########',
  '            #################              #############',
  '             ################              ##############',
  '             ################             ################',
  '             ############## #####          ###############',
  '            ###########     #######        ################',
  '     ###   ##########       #########       ###############',
  '     ###############        ##########       ####  #########',
  '    ##############          ###########             ########',
  '   ##############           ############            #########',
  '   ##############           #############            ########',
  '   #############            #############            ########',
  '   #############            ##############         ###########',
  '     ##########             ##############        ############',
  '      #########             ##############        ############',
  '      #########             ##############        ############',
  '      #########             ##############        #############',
  '     ##########             ##############        #############',
  '     ##########             ##############         ############',
  '################            ##############         ############',
  '################            #############               #######',
  '################            #############               #######',
  '#################           #############               #######',
  '#################           #############               #######',
  '#################           #############               #######',
  '#################           #############          ############',
  '    #############  ###      #############          ############',
  '     ###########  ######    ######    ####        #############',
  '     ##########   ########  ###       ####        #############',
  '      ##########  ######### ###       ####        #############',
  '      ##########   ######   #####    ####         ############',
  '      ###########   ###     #############         ############',
  '    #############          ##############          ###########',
  '   ##############          ## ##########            ##########',
  '   ###############        ### ##########             ########',
  '   ###################      ####### ##              #########',
  '    ##################      #######                 ########',
  '    ##################      ########          ###  #########',
  '     ####  ##########       ########         ###############',
  '      #     #########  #  # ########        ###############',
  '             ########  #  # ########       ###############',
  '             ################             ################',
  '             ################              ##############',
  '            #################              #############',
  '            #################      ###      ############',
  '            ########  #######  #######     ############',
  '             ######      ####  ########   ############',
  '               ###       ####  ######################',
  '                         ####  #####################',
  '                         ####  ####################',
  '                         ########################',
  '                            ####################',
  '                            ##################',
  '                            #################',
  '                            ##############',
  '                            ############',
  '                            ########',
].join('\n');

const DOTS = 4;

const AUGURIES = ["CLEAR", "DRIFT", "HALLOWED", "UNQUIET"] as const;

const LITANIES = [
  "One word in the slot. The next word replaces it.",
  "The trot holds only while that word remains.",
  "When the slot changes, the hull stands and returns.",
  "Sweeps stride. Lifts plant. No inverse is kept.",
  "A pause between pulses, that the rail may live.",
  "A stop may not pass the go that called it.",
  "Subtrim dwells in RAM until the serial rite saves it.",
  "walkCycles is kept. The gait never reads it.",
  "Pose is heard before go, and go before stop.",
  "The glass waits, 128 by 64, at address 0x3C.",
] as const;

const CLOSINGS = [
  "The spirit hears. Speak the rite.",
  "Four canticles wait. The pad is the hand.",
  "Hold to walk. Release clears the slot.",
] as const;

function hex(length: number): string {
  const alphabet = "0123456789ABCDEF";
  let out = "";
  for (let i = 0; i < length; i += 1) {
    out += alphabet[Math.floor(Math.random() * alphabet.length)];
  }
  return out;
}

function pick<T>(items: readonly T[]): T {
  return items[Math.floor(Math.random() * items.length)];
}

function pickSome<T>(items: readonly T[], count: number): T[] {
  const pool = items.slice();
  const chosen: T[] = [];
  const take = Math.min(count, pool.length);
  for (let i = 0; i < take; i += 1) {
    const index = Math.floor(Math.random() * pool.length);
    chosen.push(pool.splice(index, 1)[0]);
  }
  return chosen;
}

function pauseMs(): number {
  return 90 + Math.floor(Math.random() * 91);
}

function pushDots(steps: TypeStep[], lead: string): void {
  steps.push({ op: "text", text: `${lead} ` });
  for (let dot = 0; dot < DOTS; dot += 1) {
    steps.push({ op: "pause", ms: pauseMs() });
    steps.push({ op: "text", text: "." });
  }
  steps.push({ op: "pause", ms: pauseMs() });
  steps.push({ op: "text", text: " " });
}

const SHINE_ON = "\u0001";
const SHINE_OFF = "\u0002";
const INSIGNIA_ON = "\u0003";
const INSIGNIA_OFF = "\u0004";

export function markShine(word: string): string {
  return `${SHINE_ON}${word}${SHINE_OFF}`;
}

export function markInsigniaLine(line: string): string {
  return `${INSIGNIA_ON}${line}${INSIGNIA_OFF}`;
}

export type BootSpan = {
  text: string;
  shine: boolean;
  insignia: boolean;
};

export function splitBootLog(source: string): BootSpan[] {
  const spans: BootSpan[] = [];
  let plain = "";

  function flush(): void {
    if (!plain) return;
    spans.push({ text: plain, shine: false, insignia: false });
    plain = "";
  }

  let index = 0;
  while (index < source.length) {
    const ch = source[index];
    if (ch === SHINE_ON) {
      flush();
      const end = source.indexOf(SHINE_OFF, index + 1);
      const text = end === -1 ? source.slice(index + 1) : source.slice(index + 1, end);
      if (text) spans.push({ text, shine: true, insignia: false });
      index = end === -1 ? source.length : end + 1;
      continue;
    }
    if (ch === INSIGNIA_ON) {
      flush();
      const end = source.indexOf(INSIGNIA_OFF, index + 1);
      const text = end === -1 ? source.slice(index + 1) : source.slice(index + 1, end);
      if (text) spans.push({ text, shine: false, insignia: true });
      index = end === -1 ? source.length : end + 1;
      continue;
    }
    if (ch === SHINE_OFF || ch === INSIGNIA_OFF) {
      index += 1;
      continue;
    }
    plain += ch;
    index += 1;
  }
  flush();
  return spans;
}

function pushResolved(steps: TypeStep[], lead: string, word: string): void {
  pushDots(steps, lead);
  steps.push({ op: "text", text: `${word}\n`, block: true });
}

function pushVoice(steps: TypeStep[], name: string, status: string, office: string): void {
  steps.push({ op: "text", text: `  ${name}\n` });
  pushResolved(steps, "    status", status);
  steps.push({ op: "text", text: `    office  ${office}\n` });
}

function poseIndex(): string {
  const lines: string[] = [];
  for (let i = 0; i < POSES.length; i += 4) {
    lines.push(`    ${POSES.slice(i, i + 4).join(" ")}\n`);
  }
  return lines.join("");
}

function buildSteps(): TypeStep[] {
  const seal = `${hex(4)}-SKR`;
  const augury = pick(AUGURIES);
  const slots = loadSlots();
  const litanies = pickSome(LITANIES, 2 + Math.floor(Math.random() * 2));
  const closing = pick(CLOSINGS);
  const steps: TypeStep[] = [
    { op: "pause", ms: 480 },
    { op: "text", text: "VOX.MORTIS//COGITATOR waking\n" },
    { op: "text", text: "LOLIN.S2//SKR-01  PTRN seated\n" },
    { op: "text", text: `SEAL ${seal}  PORT 80\n` },
    { op: "text", text: "policy AP::SESAME-CONTROLLER\n\n" },
    { op: "text", text: "glass at 0x3C\n" },
    { op: "text", text: "softAP rising\n" },
    { op: "text", text: "pressingCheck seated\n\n" },
  ];

  pushResolved(steps, "Opening forge sigil archive", "KEPT");
  steps.push({ op: "text", text: "rendering ADEPTUS.MECHANICUS seal\n\n" });

  for (const line of INSIGNIA.split("\n")) {
    steps.push({ op: "insignia-line", text: line });
  }
  steps.push({ op: "text", text: "\n" });

  pushResolved(steps, "Initializing access point", "SEEK");
  steps.push({
    op: "text",
    text: `    ssid Sesame-Controller\n    host 192.168.4.1\n    seal ${seal}\n`,
  });

  pushResolved(steps, "Initializing gait frames", "BOUND");
  steps.push({
    op: "text",
    text: "    frameDelay between keys\n    walkCycles kept, never read\n",
  });

  pushResolved(steps, "Initializing canticle index", "04");
  steps.push({ op: "text", text: `    ${slots.join(" ")}\n    four keys, none shared\n` });

  pushResolved(steps, "Initializing subtrim table", "SEALED");
  steps.push({
    op: "text",
    text: "    offsets held in RAM\n    R1 R2 L1 L2 R4 R3 L3 L4\n\n",
  });

  pushResolved(steps, "the cycle", "COMPLETE");
  steps.push({ op: "text", text: "PROGRESSING TO THE WAKING\n\n" });

  steps.push({ op: "text", text: "ferrum choir {\n" });
  pushVoice(steps, "Cantor", "ONLINE", `${slots.join(" ")}.`);
  pushVoice(steps, "Motive", "BOUND", "Hold writes go. Release writes stop.");
  pushVoice(steps, "Loom", "SEATED", "Pulses from 732 to 2929.");
  pushVoice(steps, "Vigil", augury, "On /cmd?ping=1 the sign is Bad Args.");
  pushVoice(steps, "Hand", "WAITING", "ADV PORT STBD REV.");
  steps.push({ op: "text", text: "}\n" });
  steps.push({ op: "text", text: "voices written into the choir\n" });
  pushDots(steps, "the ferrum choir");
  steps.push({ op: "text", text: `${markShine("in unison")}\n`, block: true });

  steps.push({ op: "text", text: "\n*** currentCommand ***\n" });
  steps.push({ op: "text", text: "unread /api/status\n" });
  steps.push({ op: "text", text: "unread /getSettings\n" });
  steps.push({ op: "text", text: "unread /api/wifi/scan\n" });
  steps.push({ op: "text", text: "SLOT EMPTY // PTRN SKR-01\n" });
  steps.push({ op: "text", text: "*************************\n" });

  pushResolved(steps, "Opening currentCommand", "OPEN");
  pushResolved(steps, "Opening the pose index", "KEPT");
  steps.push({ op: "text", text: poseIndex() });
  pushResolved(steps, "Binding the pad to the hand", "SET");
  steps.push({ op: "text", text: "    ADV PORT STBD REV\n\n" });

  for (const line of litanies) {
    steps.push({ op: "text", text: `    ${line}\n` });
  }

  steps.push({ op: "text", text: "\n" });
  pushDots(steps, "MACHINE SPIRIT");
  steps.push({ op: "wait-spirit" });
  steps.push({ op: "spirit-word" });
  steps.push({ op: "text", text: "\n" });
  steps.push({ op: "spirit-coda" });
  steps.push({ op: "text", text: `\n>//[ VOX MORTIS: ${closing}]\n` });
  steps.push({ op: "pause", ms: 240 });
  steps.push({ op: "text", text: `$ /cmd?pose=${slots[0]}\n` });
  steps.push({ op: "pause", ms: 160 });
  steps.push({
    op: "text",
    text: ">//[ VOX MORTIS: The index hears. None shared.]\n",
    block: true,
  });
  steps.push({ op: "pause", ms: 240 });
  steps.push({ op: "text", text: "$ /cmd?go=forward\n" });
  steps.push({ op: "pause", ms: 160 });
  steps.push({
    op: "text",
    text: ">//[ VOX MORTIS: The word stays while the hand holds.]\n",
    block: true,
  });
  return steps;
}

export const BOOT_STEPS: readonly TypeStep[] = buildSteps();

export function spiritWord(link: LinkReading): SpiritWord | null {
  if (link === "connected") return "AWAKE";
  if (link === "disconnected") return "SILENT";
  return null;
}

export function spiritCoda(spirit: SpiritWord): string {
  if (spirit === "AWAKE") return "    The spirit takes the reins.\n";
  return "    Manual rite enabled. The spirit is silent.\n";
}

export function renderBootLog(spirit: SpiritWord | null): string {
  let out = "";
  for (const step of BOOT_STEPS) {
    if (step.op === "text") out += step.text;
    if (step.op === "insignia-line") out += markInsigniaLine(step.text);
    if (step.op === "spirit-word" && spirit) out += spirit;
    if (step.op === "spirit-coda" && spirit) out += spiritCoda(spirit);
  }
  return out;
}
