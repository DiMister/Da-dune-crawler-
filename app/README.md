# Sesame Drive

Local page for driving the robot. It runs in a browser, and the same build is what the Android package shows. The ESP32 is the only server. The page calls `http://192.168.4.1` and does not ask for an address.

Join `Sesame-Controller` (password `12345678`) before opening the page. That network is how the device reaches the board.

## Run

From this folder:

```
npm install
npm run dev
```

Open the URL Vite prints. The page must be served over HTTP. Opening the built files as `file://` blocks the calls to the board.

## The page

| What you do | What the page sends |
| --- | --- |
| Hold Forward, Back, Left, or Right | `GET /cmd?go=forward\|backward\|left\|right` |
| Release, cancel, or slide off the button | `GET /cmd?stop=1` |
| Tap a pose slot | `GET /cmd?pose=<name>` |

The four slots start as stand, wave, dance, and bow. **Edit slots** assigns a different pose to each one. The four stay different, and the choice stays on the device. A pose tap does nothing while a direction is held.

Under the title, the page shows whether the board is answering. It checks every few seconds with `GET /cmd?ping=1`, which does not change the walk.

## Android

From this folder:

```
npm run build
npx cap sync
```

The Android project is `android/`. The phone installs that package and joins `Sesame-Controller`. It does not load the page from the laptop.

## More detail

How the page is built is in [docs/tech-stack.md](docs/tech-stack.md). Request shapes are in [docs/api.md](../docs/api.md). How a device joins the board is in [docs/connection-and-control.md](../docs/connection-and-control.md).
