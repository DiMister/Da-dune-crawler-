---
name: Local drive app
overview: Replace the on-board captive-portal page with a small local drive page that talks to the robot on its access point. The page only drives forward, backward, left, and right.
todos:
  - id: client
    content: Add controller/ with a four-direction hold-to-walk page aimed at http://192.168.4.1
    status: completed
  - id: firmware
    content: Delete captive-portal.h, DNS hijack, and HTML routes; add CORS on /cmd
    status: completed
  - id: docs
    content: Point connection docs and task 4 at the local page and the access point
    status: in_progress
isProject: false
---

# Local drive app on the access point

The robot stays the server. A laptop joined to `Sesame-Controller` (`12345678`) opens a page hosted on the laptop, and that page calls `http://192.168.4.1`. Hold-to-walk is already how the firmware works: one `GET /cmd?go=forward|backward|left|right` sets `currentCommand`, and the gait in [sesame-firmware-main/movement-sequences.h](sesame-firmware-main/movement-sequences.h) repeats until `GET /cmd?stop=1` clears it.

```mermaid
flowchart LR
  laptopPage[Laptop page]
  ap[Sesame-Controller]
  board["ESP32 192.168.4.1"]
  gait[Walk and turn loops]
  laptopPage -->|"GET /cmd"| ap --> board --> gait
```

## New client

Add a static page under `controller/` (one HTML file with its CSS and script inline). No build step, so the same files can be wrapped later.

- Default base URL `http://192.168.4.1`, with a text field to change it.
- Four large buttons: forward, backward, left, right.
- Press sends `GET /cmd?go=<direction>`. Release, cancel, or pointer leaving the button sends `GET /cmd?stop=1`. Use pointer capture so a finger sliding off still stops.
- Queue the requests on one chain so a stop cannot overtake the go that started the step.
- Ignore extra presses while a direction is already held.
- Serve it with `python -m http.server` from `controller/`. Opening the file directly would block the browser from calling the board.

No pose buttons, sliders, settings, or gamepad. Those live only in the old page.

## Remove the old UI from the firmware

The page is the string `index_html` in [sesame-firmware-main/captive-portal.h](sesame-firmware-main/captive-portal.h) (~1000 lines), sent by `handleRoot()` in [sesame-firmware-main/sesame-firmware-main.ino](sesame-firmware-main/sesame-firmware-main.ino).

- Delete `captive-portal.h` and drop its include.
- Remove `GET /` and the catch-all that returns that HTML. Unmatched paths, including `/`, return 404. `/api/*` already returns JSON 404.
- Remove the captive DNS server (`DNSServer`, port 53, `dnsServer.start`, and the `processNextRequest()` calls in `loop()`, `delayServicing()`, and `pressingCheck()`). It exists only to force every hostname to the old page. The access point itself stays: `WiFi.softAP(AP_SSID, AP_PASS)` and `192.168.4.1`.
- Keep `GET /cmd`, `POST /api/command`, `GET /api/status`, serial control, and the walk loops.
- Leave station-mode and `/api/wifi/*` in the sketch. The app will not use them.

The old page was same-origin with the board. The laptop page is not, so `handleCommandWeb` must send `Access-Control-Allow-Origin: *` before each response. `GET /cmd` needs no preflight.

## Docs

Update [docs/connection-and-control.md](docs/connection-and-control.md) and task 4 in [docs/tasks.md](docs/tasks.md) so they describe the laptop page and the access-point address, and no longer tell you to open any website to reach a portal. Adjust the architecture bullet in [README.md](README.md) that points at `captive-portal.h`. Leave the rest of that README alone.

## Check

After the sketch is flashed, join `Sesame-Controller`, serve `controller/`, hold each direction, and confirm release stands the robot. A second press in another direction should replace the first. The board should no longer answer `http://192.168.4.1/` with the old page.
