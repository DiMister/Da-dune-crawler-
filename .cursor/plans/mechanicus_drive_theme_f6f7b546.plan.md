---
name: Mechanicus drive theme
overview: Restyle the existing drive page as an Adeptus Mechanicus cogitator, using Comp/CON’s clipped panels and path-style labels. The vehicle pattern stays Skorpius Disintegrator; this unit’s hull name is Ferrum Canticle unless you pick another from the list.
todos:
  - id: fonts-and-tokens
    content: Bundle Share Tech Mono and set crimson, brass, bone, and oil-black tokens plus clipped corners in index.css
    status: completed
  - id: chrome-copy
    content: Rebuild the header, spirit readout, canticle slots, and motive pad with path labels while keeping firmware pose ids and plain aria names
    status: completed
  - id: name-and-mark
    content: Apply Ferrum Canticle to the page title, favicon cog, Capacitor appName, and Android launcher strings
    status: completed
  - id: verify-phone
    content: "Check the page at phone width: pose fire, hold-to-drive, rebind, and no duplicate slots"
    status: completed
isProject: false
---

# Mechanicus cogitator theme

The drive page stays the same tool: link check, four pose slots, hold-to-drive pad. Only the chrome, type, and visible wording change. Pose ids sent to the board stay `stand`, `wave`, and the rest in [app/src/poses.ts](app/src/poses.ts). The Wi-Fi name stays `Sesame-Controller`, and the Android package id stays `com.sesame.drive`. Saved slots stay under `sesame-pose-slots`.

The phone has no internet on that access point ([app/docs/tech-stack.md](app/docs/tech-stack.md)), so any font is bundled in the app. No Google Fonts link.

## Hull name

The pattern is the **Skorpius Disintegrator** (canonical spelling). This machine’s name, shown in the system bar:

**Ferrum Canticle** — the ferrumite cannon is that tank’s gun, and a canticle is a machine prayer. Bar text: `SKORPIUS.DISINTEGRATOR// FERRUM CANTICLE`

Other names, same layout, swap the last token if you want one of these instead:

- **Belleros Psalm** — the energy-cannon variant of the same tank
- **Ash Rite IX** — a numbered Skitarii rite
- **Vox-Scorpia** — “voice of the scorpion,” shortest launcher label
- **Litany of Erasure** — the gun’s work as a prayer
- **Noospheric Sting** — the data-link as the tail

Browser title and the Android launcher label become the hull name. [app/capacitor.config.json](app/capacitor.config.json) `appName` and [app/android/app/src/main/res/values/strings.xml](app/android/app/src/main/res/values/strings.xml) `app_name` / `title_activity_main` follow it. The launcher name only updates after the next Android build.

## What to borrow from Comp/CON

[compcon.app](https://compcon.app/#/) v3 reads as a machine interface: a crimson bar (`CC.SYSADMIN// NOTIFY`), a corner stamp (`V.3.0.10A`), dark panels with a clipped corner, and short path labels. Take that structure. Do not copy Lancer’s hex mark or pink accent.

Adeptus Mechanicus color, on the same structure:

- Oil black ground, bone text
- Martian crimson for the system bar and section marks
- Brass for the held drive key, rules, and the cog
- Awake link in verdigris, silent link in dried blood

Comp/CON’s corner rule, applied here: a clipped top-left means a control (pose key, drive key, rebind). A clipped bottom-right means a readout (spirit status). The pose dropdown gets a brass bar on its right edge, the same “this is a field” mark Comp/CON uses.

## Screen

```mermaid
flowchart TD
  bar["Crimson bar: cog plus SKORPIUS.DISINTEGRATOR// FERRUM CANTICLE, stamp PTRN SKR-01"]
  spirit["Readout, clipped bottom-right: SPIRIT :: AWAKE"]
  rites["// CANTICLES and REBIND, four numbered slots"]
  motive["// MOTIVE pad: ADV forward, PORT left, STBD right, REV back"]
  bar --> spirit --> rites --> motive
```

Visible cant, plain words for anyone using a screen reader:

- Link: `RITE :: QUERY`, `SPIRIT :: AWAKE`, `SPIRIT :: SILENT`, with aria labels Checking, Connected, and Not connected
- Poses header `// CANTICLES`; edit button shows `REBIND` / `SEAL` and keeps the aria labels “Edit slots” / “Done”
- Each slot shows `01`–`04` plus the firmware pose name
- Drive keys show a short command over the plain word (`ADV` / `forward`, `REV` / `back`, `PORT` / `left`, `STBD` / `right`). `aria-label` stays Forward, Back, Left, Right

No invented gauges. The only live line is the existing ping.

Type is one bundled face, **Share Tech Mono** (SIL Open Font License, latin subset woff2 under `app/public/fonts/`). The hull name can use the same face, tracked out, so the bar matches Comp/CON’s wordmark and the APK stays small. A faint cog watermark sits behind the page; the bar icon is a small inline cog. [app/public/favicon.svg](app/public/favicon.svg) replaces the purple Vite mark with that cog in brass on crimson.

Buttons keep their current hit size (pose keys about 4.25rem, drive keys about 5.25rem). Held state stays a full-key brass fill. Layout stays one column, `max-width: 32rem`, pad at the bottom.

## Files

- [app/src/index.css](app/src/index.css) — tokens, clipped panels, bar, mono, hold state
- [app/src/App.tsx](app/src/App.tsx) — system bar, stamp, spirit readout
- [app/src/PoseSlots.tsx](app/src/PoseSlots.tsx) and [app/src/DrivePad.tsx](app/src/DrivePad.tsx) — path labels and dual captions
- [app/index.html](app/index.html) — title
- [app/public/favicon.svg](app/public/favicon.svg) and bundled font
- Android label strings and Capacitor `appName`

Docs stay as they are. They still describe the access point correctly.

## Check

With `npm run dev` already on port 5173, open the page at a phone width, fire a pose, hold a direction so the brass hold state shows, toggle rebind, and confirm the four slots still cannot duplicate a pose. The link line will read silent unless the laptop is on `Sesame-Controller`.
