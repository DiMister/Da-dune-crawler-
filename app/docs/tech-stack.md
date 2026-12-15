# Local app tech stack

The drive UI is a web app. The same build is what an Android package shows. The ESP32 stays the only server.

This folder is that page. `npm run dev` serves it. The robot API does not change. Request shapes are in [docs/api.md](../../docs/api.md). How a device joins the board is in [docs/connection-and-control.md](../../docs/connection-and-control.md).

## Pieces

| Piece | Where it runs | Job |
| --- | --- | --- |
| Vite, React, TypeScript | Browser on a laptop, or a WebView inside the Android app | Drive UI: hold-to-walk buttons, four pose slots, connection status, request queue |
| Capacitor | Build machine, then the phone | Wraps the production web build in an Android app |
| CSS | With the web build | Layout for the pad |
| Python | Computer only (repository `scripts/`) | Compile and upload firmware. Later, tools that generate walk angles |
| ESP32 HTTP server | The robot, port 80 | Accepts `GET /cmd` and the other routes. Address on the access point is `http://192.168.4.1` |

There is no app backend. TypeScript does not run a server for the phone. The board address is `http://192.168.4.1` in the client. The page does not ask for it. It calls the board with `fetch`: `GET /cmd?go=forward|backward|left|right` while a direction is held, `GET /cmd?stop=1` on release, and `GET /cmd?pose=<name>` when one of the four pose slots is tapped.

Every few seconds the page also sends `GET /cmd?ping=1`. That argument does not change the command slot. The page shows whether the board answered.

## Web app

Vite is the dev server and the production bundler. React components and TypeScript are the UI. Screen state stays in React (`useState` and one chained `fetch`). Four directions do not need a state library or a component kit.

On a laptop, `npm run dev` serves the page. The laptop must be joined to `Sesame-Controller` so the page can reach `http://192.168.4.1`. Opening the built files as `file://` blocks those calls, which is why the page is served over HTTP.

## Android

Capacitor copies the Vite production build into `android/` and loads those files in a WebView. `npm run build` then `npx cap sync` refreshes that copy. The phone installs that package. It does not load the UI from the laptop or from the internet. The WebView scheme is `http`, and the manifest allows cleartext so `fetch` can reach `http://192.168.4.1`.

That matters because the normal link is the robot access point. A phone joined to `Sesame-Controller` has no route to the public internet, so fonts, scripts, and the page itself have to already be inside the APK.

The board speaks plain HTTP. The Android app must allow cleartext traffic to `192.168.4.1`. The firmware already sends `Access-Control-Allow-Origin: *` on `GET /cmd`, so the WebView can call that route from its own origin.

## Python

Python stays off the phone. `scripts/compile_and_deploy.py` and `scripts/deploy.py` in the repository root flash the board from the computer. Kinematics and new walk cycles, when they are built, are computer-side tools that emit angles. The firmware still plays those angles. The phone app only sends the existing commands.

## What the phone sends

Hold and release are the drive loop. Commands are queued on one chain so a stop cannot overtake the go that started the step. A second press is ignored while a direction is already held. Release, cancel, or the pointer leaving the button sends stop. Pointer capture covers a finger sliding off the button.

Four slots sit beside that pad. Each slot sends one pose name from the API, and the four names stay different. The assignment is stored on the device. A pose tap is ignored while a direction is held, and it does not send stop. The pose clears the command slot itself when it finishes.

The health check is not on that chain. A slow answer cannot delay a stop.

The access point password only decides who can join `Sesame-Controller`. The HTTP API has no login.
