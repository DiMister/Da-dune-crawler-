---
name: Drive pose slots
overview: "Add a Vite + React drive app that calls the robot only through GET /cmd: hold-to-walk for the four directions, plus four saved slots the user assigns from the firmware’s one-shot poses."
todos:
  - id: scaffold
    content: Scaffold app/ with Vite, React, and TypeScript, and a persisted robot base URL
    status: completed
  - id: queue
    content: Add a single fetch chain for GET /cmd go, stop, and pose
    status: completed
  - id: drive
    content: Build the four-direction hold-to-walk pad with pointer capture
    status: completed
  - id: slots
    content: Add four unique pose slots, an edit mode, and localStorage
    status: completed
  - id: android
    content: Add Capacitor Android with HTTP cleartext to 192.168.4.1
    status: completed
  - id: docs
    content: Retarget connection, API, tasks, and tech-stack docs to the new app
    status: completed
isProject: false
---

# Drive app with four pose slots

The ESP32 stays the only server. There is no app backend and no firmware change. [`controller/index.html`](docs/tech-stack.md) is described in the docs but is not in this repo, so the new UI is a Vite app under `app/`. The phone package is that same production build in a Capacitor WebView, as [docs/tech-stack.md](docs/tech-stack.md) specifies.

Only [`GET /cmd`](docs/api.md) is usable from another origin. `handleCommandWeb` in [sesame-firmware-main/sesame-firmware-main.ino](sesame-firmware-main/sesame-firmware-main.ino) sends `Access-Control-Allow-Origin: *`. `POST /api/command` and `GET /api/status` do not, so the page will not call them.

```mermaid
flowchart LR
  app[Vite page or WebView]
  board["ESP32 GET /cmd"]
  slot[currentCommand]
  app -->|"go while held"| board
  app -->|"stop=1 on release"| board
  app -->|"pose from a slot"| board
  board --> slot
```

## Client

Scaffold `app/` with Vite, React, and TypeScript. No state library and no component kit. Screen state is `useState`. One module owns a single `fetch` chain so a stop cannot pass the go that started the step. Requests are plain GETs with no custom headers (no preflight).

- Base URL defaults to `http://192.168.4.1`, editable, stored in `localStorage`.
- Hold Forward, Back, Left, or Right sends `GET /cmd?go=forward|backward|left|right`. A second press is ignored while a direction is already held.
- Release, cancel, or the pointer leaving the button sends `GET /cmd?stop=1`. Pointer capture covers a finger sliding off.
- Assets stay in the bundle. No remote fonts or scripts, because a phone on `Sesame-Controller` has no internet.

## Four pose slots

The slots send the one-shot names from [docs/api.md](docs/api.md): `rest`, `stand`, `wave`, `dance`, `swim`, `point`, `pushup`, `bow`, `cute`, `freaky`, `worm`, `shake`, `shrug`, `dead`, `crab`. Each slot stores one of those names. The four values stay different. Defaults: stand, wave, dance, bow. Assignments live in `localStorage`.

- An edit control switches the row from “fire” to “assign.” In edit mode, a slot picks from the poses the other three are not using.
- A tap in drive mode enqueues `GET /cmd?pose=<name>` on the same chain. It does not send stop afterward; these poses clear `currentCommand` themselves when they finish.
- A pose tap is ignored while a direction is held, so the later release cannot wipe the pose with `stop=1`.
- A new pose overwrites the previous one, which is already how `currentCommand` works.

Walk directions are not slots. Servo jogs, settings, and Wi-Fi routes stay off this page.

## Android

Add Capacitor with `webDir` set to the Vite `dist`. Set the Android WebView scheme to `http` and allow cleartext to `192.168.4.1`, so `fetch` to the board is not blocked as mixed content. The APK loads the bundled files; it does not load the UI from the laptop.

## Docs

Point [docs/connection-and-control.md](docs/connection-and-control.md), task 4 in [docs/tasks.md](docs/tasks.md), the closing line of [docs/api.md](docs/api.md), and the “current page” sentence in [docs/tech-stack.md](docs/tech-stack.md) at `app/` and `npm run dev` instead of `python -m http.server` in `controller/`. Mention the four pose slots next to the hold-to-walk gestures.

## Check

On a laptop joined to `Sesame-Controller`, `npm run dev`, hold each direction and confirm release stands the robot. Assign four different poses, tap each, and confirm a tap does not send stop. Change a slot, reload, and confirm the assignment is still there. A pose tap during a held direction should do nothing until that direction is released.
