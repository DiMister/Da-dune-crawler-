# Connection and remote control

The ESP32 is the robot. A laptop does not talk to the servos directly. It talks to a small web server on the board, and that server writes a single string, `currentCommand`. The main loop reads that string and runs the matching pose.

```
laptop drive page
        │  HTTP on port 80
        ▼
WebServer  ──writes──►  currentCommand
                              │
                         loop() each tick
                              │
                              ▼
                     movement sequences
                              │
                              ▼
                         8 servos
```

The server and the poses live in `sesame-firmware-main.ino` and `movement-sequences.h`. The drive page is the Vite app in `app/`, hosted on the laptop or inside the Android package. It is not stored on the board. How to run it is in `app/README.md`. Request and response shapes are in `docs/api.md`.

## How a device connects

On boot the board always starts its own Wi-Fi network (access point mode). A home network is optional and off by default.

| Setting | Default | Role |
| --- | --- | --- |
| `AP_SSID` | `Sesame-Controller` | Name of the robot’s network |
| `AP_PASS` | `12345678` | Password (WPA, at least 8 characters) |
| `ENABLE_NETWORK_MODE` | `false` | Join a router at boot |
| `NETWORK_SSID` / `NETWORK_PASS` | empty | Router credentials for that boot join |
| `deviceHostname` | `sesame-robot` | mDNS name (`sesame-robot.local`) |

### Access point (the normal path)

1. `WiFi.persistent(false)` so runtime Wi-Fi passwords are not written to flash.
2. `WiFi.mode(WIFI_AP)` starts the radio as an access point only.
3. `WiFi.softAP(AP_SSID, AP_PASS)` brings up `Sesame-Controller`. The board’s address on that network is `WiFi.softAPIP()`, normally `192.168.4.1`.
4. `server.begin()` starts HTTP on port 80.

Join `Sesame-Controller` with password `12345678`. From `app/` run `npm run dev` and open that local page. The page calls `http://192.168.4.1`. The board does not serve the page, and it does not hijack DNS. Unmatched paths return 404. Paths under `/api/` that do not exist return JSON 404.

The OLED scrolls the SSID, password, and IP until the first command arrives. After that, `recordInput()` hides the scroll so the screen stays clear while you drive.

### Joining another network

Two ways, both keep the access point up (`WIFI_AP_STA`) so a client can stay on `Sesame-Controller` while the robot also has a LAN address. The drive page does not call these routes. They remain on the board.

**Compile-time.** Set `ENABLE_NETWORK_MODE` to `true` and fill in `NETWORK_SSID` / `NETWORK_PASS`. `connectToWifi()` blocks during `setup()` (the web server is not running yet), waits up to 10 seconds, and gives up on a bad password or a missing SSID. Failure falls back to access-point only.

**From the Wi-Fi routes.** This path must not block HTTP, because a blocking connect freezes the server and a channel change can drop clients off the access point.

1. **Scan.** `GET /api/wifi/scan` starts `WiFi.scanNetworks(true)` (async). While the scan runs the handler returns `{"scanning":true}`. Poll about once a second, then the handler returns a JSON array of `{ssid, rssi, secure}`. If the radio was access-point only, the station interface is turned on for the scan and turned back off afterward (`wifiRestoreApOnly`).
2. **Connect.** `POST /api/wifi/connect` with form fields `ssid` and `password` only queues the attempt (`WIFI_SETUP_QUEUED`) and returns `{"success":true,"pending":true}` immediately. The password stays in RAM only until the attempt finishes.
3. **Background join.** `updateWifiSetup()`, called from `loop()`, waits 300 ms so the HTTP response can leave, then calls `WiFi.begin`. It polls `WiFi.status()` until connected, a hard failure, or 15 seconds. Success stores `networkIP`, restarts mDNS, and puts the new address back on the OLED. Failure calls `WiFi.disconnect()`, clears the “connected” flag, and records `lastError`.
4. **Status.** `GET /api/wifi/status` reports `connected`, `connecting`, `lastError`, and when joined: `ssid`, `ip`, `host` (`sesame-robot.local`), `mdns`, and `rssi`.

After a successful join the robot is reachable two ways at once: `http://192.168.4.1` on its own network, and `http://<LAN-IP>` or `http://sesame-robot.local` from devices on the router. `MDNS.begin` plus `MDNS.addService("http", "tcp", 80)` is what makes the `.local` name resolve. Every 5 seconds `updateWifiSetup()` checks whether the station link is still up and updates `networkConnected` if the router drops it.

The same web server handles both interfaces. There is no second control protocol for “network mode.”

## How a command becomes motion

The drive app is a Vite page. Its buttons call `fetch()` against the robot. Nothing is WebSocket or Bluetooth; control is ordinary HTTP.

The page sends one request at a time, chained so a release cannot overtake the press that started the step. The board has one slot: `currentCommand`. A new request overwrites it. `stop` clears it. A second direction is ignored until the held button is released. A pose tap is ignored while a direction is held, so that release cannot clear the pose.

### Drive page

| Gesture | Request | What the firmware does |
| --- | --- | --- |
| Hold Forward, Back, Left, or Right | `GET /cmd?go=forward\|backward\|left\|right` | Sets `currentCommand` to that word |
| Release, cancel, or slide off the button | `GET /cmd?stop=1` | Sets `currentCommand` to `""` |
| Tap one of the four pose slots | `GET /cmd?pose=<name>` | Sets `currentCommand` to that pose. The pose clears the slot when it finishes |

The four slots start as stand, wave, dance, and bow. Edit slots assigns a different pose name to each one. The four stay different, and the assignment is stored in the browser.

`handleCommandWeb` answers `200 OK` before the gait runs, and sends `Access-Control-Allow-Origin: *` so the laptop page is allowed to read the response. The drive page sends `pose` for those slots. It does not send `motor` arguments.

Hold-to-walk works because the walk and turn sequences loop only while `currentCommand` is still that direction. Between frames, `pressingCheck()` keeps servicing HTTP. If a `stop` (or a different command) arrives, it stands the robot and returns. One-shot poses clear `currentCommand` themselves when they finish, so they do not repeat.

`loop()` is the dispatcher. It copies `currentCommand` and calls the matching function in `movement-sequences.h`: `forward`, `backward`, `left`, and `right` run the walk and turn cycles; `rest`, `stand`, `wave`, `dance`, `swim`, `point`, `pushup`, `bow`, `cute`, `freaky`, `worm`, `shake`, `shrug`, `dead`, and `crab` run the one-shot poses.

During a pose, `delayServicing()` and `pressingCheck()` call `server.handleClient()` instead of a bare `delay()`. That is why a stop press is seen in the middle of a step. `setServoAngle()` adds the per-servo subtrim, clamps to 0–180, writes the PWM pulse, then waits `motorCurrentDelay` milliseconds (default 20) while still servicing the network.

### JSON API

Anything that can HTTP POST can drive the robot without the page. `POST /api/command` with a body containing `"command":"<name>"` sets `currentCommand` the same way `/cmd` does. `"command":"stop"` clears it. The parser is a string search, not a JSON library, so the body needs that exact field.

`GET /api/status` returns the current command, whether station mode is up, the access-point IP, and the LAN IP when joined.

`GET /getSettings` returns `frameDelay`, `walkCycles`, and `motorCurrentDelay`.

### USB serial

The USB serial port is a third control path, meant for wiring and trim, not for the phone. A line ending in newline is parsed in `loop()`:

- `run walk` / `rn wf`, `rn wb`, `rn tl`, `rn tr` run one walk or turn cycle, then clear the command.
- `rn wv`, `rn dn`, `rn sw`, and the other short codes start the matching pose.
- `<motor 0-7> <angle>` or `all <angle>` writes servos directly.
- `subtrim <motor> <value>` sets an offset from -90 to +90 degrees. `subtrim save` prints a line you can paste back into the firmware. Subtrim is RAM-only until you do that.

## Request map

| Method and path | Handler | Effect |
| --- | --- | --- |
| `GET /cmd` | `handleCommandWeb` | Pose, walk, stop, or one servo. CORS header `*` |
| `GET /getSettings` | `handleGetSettings` | Read timing |
| `GET /setSettings` | `handleSetSettings` | Write timing |
| `GET /api/status` | `handleGetStatus` | Command and IP status |
| `POST /api/command` | `handleApiCommand` | Set `currentCommand` from JSON |
| `GET /api/wifi/scan` | `handleWifiScan` | Nearby 2.4 GHz networks |
| `POST /api/wifi/connect` | `handleWifiConnect` | Queue a station join |
| `GET /api/wifi/status` | `handleWifiStatus` | Join progress and address |
| any other path | `handleNotFound` | 404. JSON under `/api/`, plain text otherwise |

There is no authentication on these routes. Anyone on `Sesame-Controller`, or on the LAN after the robot joins a router, can send commands. The access-point password only gates who can join the robot’s own network.
