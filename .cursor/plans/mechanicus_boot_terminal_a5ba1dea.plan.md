---
name: Mechanicus boot terminal
overview: Add a start screen that types an Adeptus Mechanicus boot log in a terminal, then opens the existing drive page. The log is original copy in the COMP/CON startup rhythm, using the crimson, brass, and bone tokens already on the page.
todos:
  - id: boot-log
    content: Add bootLog.ts with an original ASCII cog banner and the rite lines, including a spirit token filled from the live probe
    status: completed
  - id: terminal
    content: "Build BootTerminal: fast character print, dotted pauses, scroll-to-end, tap or key to abridge, reduced motion shows the full log"
    status: completed
  - id: start-screen
    content: Add the start screen with // AWAKENING, the terminal, and ENGAGE, and swap it for the existing drive body in App without remounting the bar or the link probe
    status: completed
  - id: styles
    content: Style the terminal as a clipped readout and ENGAGE as a clipped control with the existing crimson, brass, and bone tokens
    status: completed
  - id: verify
    content: At phone width, watch the log type, abridge it, engage into the pad, and confirm reduced motion shows the full log at once
    status: completed
isProject: false
---

# Boot terminal and start screen

The drive page stays the same tool. A start screen sits in front of it. On that screen a terminal types a short rite log, the way COMP/CON’s main menu types its startup log: fast character print, dotted pauses that resolve to a word, the view stuck to the latest line, and a closing prompt. ENGAGE is usable while the log is still printing. Tap the terminal to finish the print early.

The live [compcon.app](https://compcon.app/#/) home is the notify card. The behavior to match is the typed log on COMP/CON’s main menu (`CCLog` plus the GMS startup script): speed about 2ms per character, pauses on `....`, then a line like `>//[ COMP/CON: Welcome, Lancer. Input Command.]`. Do not copy that text, the GMS fiction, or Lancer’s mark. The log is an original machine rite for this hull.

Hull name stays **Vox Mortis**. Path stays `SKORPIUS.DISINTEGRATOR//`. Stamp stays `PTRN` / `SKR-01`. Pose ids, the board URL, and slot storage stay as they are.

## Screen

```mermaid
flowchart TD
  load[Page load] --> start[Start screen]
  start --> term[Terminal types the rite]
  start --> engage[ENGAGE]
  term --> done[Log finishes or is abridged]
  engage --> drive[Existing canticles and motive pad]
```

The system bar and the spirit readout stay mounted the whole time, so engaging does not rebuild them. Only the body swaps.

Start body, top to bottom, same column and `max-width: 32rem` as [app/src/App.tsx](app/src/App.tsx):

- Heading `// AWAKENING`, same style as `// CANTICLES` and `// MOTIVE`
- A readout panel, clipped on the bottom-right, fixed height so ENGAGE stays on screen. Inside it, a `<pre>` types the log and scrolls to the end as lines arrive
- A full-width control, clipped on the top-left, labeled `ENGAGE`, with aria-label “Open drive controls”

The spirit line under the bar keeps the current words (`RITE :: QUERY`, `SPIRIT :: AWAKE`, `SPIRIT :: SILENT`) and the plain aria names. The log’s last status word uses that same result.

Refresh returns to the start screen. There is no control on the drive page to go back.

## Log

New [app/src/bootLog.ts](app/src/bootLog.ts) holds the script as data: a short ASCII cog banner that fits about 36 columns, then rite lines. A small typer in the terminal component prints it. No TypeIt and no new dependency. The phone is offline on `Sesame-Controller`, and Share Tech Mono is already bundled.

Shape of the script, in the GMS rhythm:

- Unit line: `VOX.MORTIS//COGITATOR` and `SKORPIUS.DISINTEGRATOR  PTRN SKR-01`
- The ASCII cog, printed as a block
- Four init lines that print `....` with a short pause, then a closing word: noosphere `SEEK`, motive looms `BOUND`, canticle index `04`, subtrim table `SEALED`
- One line that waits on the existing probe in [app/src/robot.ts](app/src/robot.ts), then prints `AWAKE` or `SILENT`. If the probe is still checking, the dots hold until it settles. The probe already aborts at 2 seconds
- Closing prompt: `>//[ VOX MORTIS: The spirit hears. Speak the rite.]`

The probe starts on load, as it does now, so the status can be ready before the log reaches that line.

Abridge: a click or tap on the terminal, or Enter or Escape while the start screen is showing, prints the rest at once, including the spirit word if it is already known. If the probe is still out, that line stays `....` until the probe returns, then fills in.

`prefers-reduced-motion: reduce` renders the full log immediately, with no cursor blink. The cog spin already bails out the same way in [app/src/index.css](app/src/index.css).

The terminal is a log for sighted reading. It is `aria-hidden`, so a screen reader gets the spirit readout and the ENGAGE button, not a stream of characters. ENGAGE is focused when the start screen mounts.

## Files

- [app/src/bootLog.ts](app/src/bootLog.ts) — ASCII banner and rite lines
- [app/src/BootTerminal.tsx](app/src/BootTerminal.tsx) — typer, scroll-to-end, abridge, reduced motion
- [app/src/StartScreen.tsx](app/src/StartScreen.tsx) — `// AWAKENING`, terminal, ENGAGE
- [app/src/App.tsx](app/src/App.tsx) — `start` or `drive` phase. Bar, cog, and link probe stay. Body is the start screen or the current slots plus pad
- [app/src/index.css](app/src/index.css) — terminal panel, pre, cursor, ENGAGE, using the existing `--bg`, `--panel`, `--brass`, `--crimson`, `--ink`, and `--cut` tokens

Drive controls, pose firing, and rebind stay untouched.
