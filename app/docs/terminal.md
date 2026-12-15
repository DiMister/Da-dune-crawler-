# Terminal philosophy

The awakening screen is a cogitator speaking before it hands over the controls. It is not a second dashboard. The drive page stays the tool: link, four canticle slots, hold-to-drive. The terminal is the rite that plays while that tool is still closed.

The shape comes from COMP/CON’s main-menu log: a tall scrolling column, a thin scale on one edge, fast character print, dotted pauses that resolve to a word, and a closing prompt. The words are this hull’s. Vox Mortis, pattern SKR-01, on a Skorpius Disintegrator. Do not paste Lancer’s startup script, its manufacturers, or its fiction into the rite.

## What the log is allowed to know

One line waits on the machine. `MACHINE SPIRIT` holds on the same probe the spirit readout uses. When the board answers, the word is `AWAKE` and the coda says the spirit takes the reins. When it does not, the word is `SILENT` and the coda says the manual rite is enabled. That is the only sentence that may change because of a live result.

Everything else is ceremony. Seals, auguries, and litanies are the cogitator talking about this hull's real parts: the access point, the gait, the eight servos, the pose index, and the routes. They are not sensors. A future line may not invent a battery, a temperature, a range, or a fault the page does not actually read. If a check is flavor, it resolves to a fixed word or a roll. If it is a fact, it has to be the probe. A setting the page does not read may be named. Its current number may not be printed. `frameDelay`, `motorCurrentDelay`, and the subtrim degrees are names. `192.168.4.1`, port 80, the pulse map `732` to `2929`, and the glass at `0x3C` are fixed in this firmware, so the rite may say them.

| Line | Kind | Resolves to |
| --- | --- | --- |
| Access point, gait frames, canticle index, subtrim | Ceremony | A fixed word (`SEEK`, `BOUND`, `04`, `SEALED`) |
| Seal, augury, litanies, closing prompt, dot pauses | Ceremony, rolled once per page load | A token from the lists in `bootLog.ts`. The four canticle names are the slots stored for this page, read once when the script is built. |
| Choir, cycle, command slot, pose index, pad binding, unread routes, policy, command echoes | Ceremony | Fixed rite text. Vigil's status is the rolled augury. An unread route is a path this page does not call. It is not a fault from the hull. |
| Chorus lock | Ceremony | `in unison` is the only phrase that shines. |
| Machine spirit, and the coda under it | Live | `AWAKE` or `SILENT` from the probe |

## One roll per opening

`buildSteps()` runs when the module loads. The typer and the full-text render share that script. Skipping the print finishes the roll already on screen. It does not deal a new seal.

Refresh starts a new rite. Leaving the start screen does not. There is no control on the drive page that replays it.

The roll is allowed to feel uneven. Dot pauses sit between 90ms and 180ms. Two or three litanies are chosen from a short list. The augury is one word from `CLEAR`, `DRIFT`, `HALLOWED`, or `UNQUIET`. None of those outcomes should be styled as an alarm. `DRIFT` and `UNQUIET` are moods of the rite, not failures.

## The driver is not locked out

The input line stays hidden for one second, so the chant can start before the hand is offered. It then sits on the glass as `$ engage?` with a cursor and a brass `YES`, and the rest of the log keeps printing above it. A tap on the log, Enter, or Escape still finishes the print and reveals that line at once. Reduced motion shows it immediately.

If the probe has not settled, the spirit line stays on its dots until the probe returns, then the word and the coda fill in. Reduced motion paints the whole roll immediately and does not blink the cursor.

The log is hidden from the accessibility tree. A screen reader gets the input line, not a stream of characters.

## How a line should sound

The voice is a machine prayer, short enough to scan.

- A path names a place: `VOX.MORTIS//COGITATOR`, `LOLIN.S2//SKR-01`.
- A boot line names a subsystem, pauses on four dots, then one word. The word lands as a block, not letter by letter.
- An unread route is rite text. It is a real path the drive page leaves closed, not a fault the hull reported.
- Detail sits indented under the check. The SSID and host, the four seated canticles, the servo names in firmware order.
- A litany is one sentence about a real behavior. It does not give an order the pad cannot perform, and it does not state a joint angle the pose does not use.
- The prompt hands the rite to the hand: `>//[ VOX MORTIS: … ]`.
- The waking names five offices: Cantor (the four pose slots), Motive (hold writes `go`, release writes `stop`), Loom (the servo pulses), Vigil (the ping on `/cmd`), and Hand (the pad). Each status lands as one word. Only `in unison` shines: a brass glow, then a brief crimson-and-cold split. Reduced motion keeps the glow and drops the split.

The box is a screen set into the cogitator, not a card of copy. A brass housing holds a recessed glass well: a path rail, the same corner ticks on all four corners of the glass, and a soft scan. The housing is square. There is no side ruler. The log scrolls to the latest line. The glass fills the rest of the screen, and the input line is its last row.

After the opening system lines, the terminal opens the forge sigil archive and announces the seal render. The cog-skull is stored in `INSIGNIA`, not as a picture, and the terminal prints it one complete row at a time before continuing the rite.

The script lives in [app/src/bootLog.ts](../src/bootLog.ts). The console that types it lives in [app/src/BootTerminal.tsx](../src/BootTerminal.tsx).
