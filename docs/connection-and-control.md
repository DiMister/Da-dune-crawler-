# Connection and remote control

The ESP32 is the robot. A phone, laptop, or gamepad does not talk to the servos directly. It talks to a small web server on the board, and that server writes a single string, `currentCommand`. The main loop reads that string and runs the matching pose.

```
phone / laptop / gamepad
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

All of this lives in `sesame-firmware-main.ino`, `captive-portal.h` (the controller page), and `movement-sequences.h` (the poses).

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
4. A DNS server on port 53 answers every name (`"*"`) with that address. Any site a phone tries to open is steered at the robot. That is the captive portal.
5. `server.begin()` starts HTTP on port 80.

Join `Sesame-Controller` with password `12345678`. Open `http://192.168.4.1`, or let the phone’s captive-portal popup load the same page. Unmatched URLs that are not under `/api/` are answered with the controller HTML (`handleNotFound` → `handleRoot`). `/api/...` typos return JSON 404 so a client does not mistake the page for an API result.

The OLED scrolls the SSID, password, and IP until the first command arrives. After that, `recordInput()` hides the scroll so the screen stays clear while you drive.

### Joining another network

Two ways, both keep the access point up (`WIFI_AP_STA`) so the phone can stay on `Sesame-Controller` while the robot also has a LAN address.

**Compile-time.** Set `ENABLE_NETWORK_MODE` to `true` and fill in `NETWORK_SSID` / `NETWORK_PASS`. `connectToWifi()` blocks during `setup()` (the web server is not running yet), waits up to 10 seconds, and gives up on a bad password or a missing SSID. Failure falls back to access-point only.

**From the controller page (Settings → WiFi).** This path must not block HTTP, because a blocking connect freezes the captive portal and a channel change can drop the phone off the access point.

1. **Scan.** `GET /api/wifi/scan` starts `WiFi.scanNetworks(true)` (async). While the scan runs the handler returns `{"scanning":true}`. The page polls about once a second, then receives a JSON array of `{ssid, rssi, secure}`. If the radio was access-point only, the station interface is turned on for the scan and turned back off afterward (`wifiRestoreApOnly`).
2. **Connect.** `POST /api/wifi/connect` with form fields `ssid` and `password` only queues the attempt (`WIFI_SETUP_QUEUED`) and returns `{"success":true,"pending":true}` immediately. The password stays in RAM only until the attempt finishes.
3. **Background join.** `updateWifiSetup()`, called from `loop()`, waits 300 ms so the HTTP response can leave, then calls `WiFi.begin`. It polls `WiFi.status()` until connected, a hard failure, or 15 seconds. Success stores `networkIP`, restarts mDNS, and puts the new address back on the OLED. Failure calls `WiFi.disconnect()`, clears the “connected” flag, and records `lastError` for the page.
4. **Status.** `GET /api/wifi/status` is what the page polls. It reports `connected`, `connecting`, `lastError`, and when joined: `ssid`, `ip`, `host` (`sesame-robot.local`), `mdns`, and `rssi`.

After a successful join the robot is reachable two ways at once: `http://192.168.4.1` on its own network, and `http://<LAN-IP>` or `http://sesame-robot.local` from devices on the router. `MDNS.begin` plus `MDNS.addService("http", "tcp", 80)` is what makes the `.local` name resolve. Every 5 seconds `updateWifiSetup()` checks whether the station link is still up and updates `networkConnected` if the router drops it.

The same web server handles both interfaces. There is no second control protocol for “network mode.”

## How a command becomes motion

The controller page is the string `index_html` in `captive-portal.h`, stored in flash and sent by `GET /`. Buttons call `fetch()` against the robot. Nothing is WebSocket or Bluetooth; control is ordinary HTTP.

The page keeps a client-side cap of 3 in-flight commands (`commandQueue`). That counter is only in the browser. It drops one slot per second and does not reflect a queue on the ESP32. The board has one slot: `currentCommand`. A new request overwrites it. `stop` clears it.

### Browser controls

| Gesture | Request | What the firmware does |
| --- | --- | --- |
| Hold a D-pad arrow | `GET /cmd?go=forward\|backward\|left\|right` | Sets `currentCommand` to that word |
| Release the arrow, or STOP ALL | `GET /cmd?stop=1` | Sets `currentCommand` to `""` |
| Pose button | `GET /cmd?pose=<name>` | Sets `currentCommand` to `rest`, `stand`, `wave`, `dance`, `swim`, `point`, `pushup`, `bow`, `cute`, `freaky`, `worm`, `shake`, `shrug`, `dead`, or `crab` |
| Motor slider | `GET /cmd?motor=<1-8>&value=<0-180>` | Writes that servo immediately. Does not set `currentCommand` |
| Save settings | `GET /setSettings?frameDelay=&walkCycles=&motorCurrentDelay=` | Updates timing globals used by the poses |

`handleCommandWeb` answers `200 OK` before the pose runs, so the browser is not stuck for the length of a dance. Bad motor numbers or angles get `400`.

Hold-to-walk works because the walk and turn sequences loop only while `currentCommand` is still that direction. Between frames, `pressingCheck()` keeps servicing HTTP and DNS. If a `stop` (or a different command) arrives, it stands the robot and returns. One-shot poses clear `currentCommand` themselves when they finish, so they do not repeat.

`loop()` is the dispatcher. It copies `currentCommand` and calls the matching function in `movement-sequences.h`: `forward`, `backward`, `left`, and `right` run the walk and turn cycles; `rest`, `stand`, `wave`, `dance`, `swim`, `point`, `pushup`, `bow`, `cute`, `freaky`, `worm`, `shake`, `shrug`, `dead`, and `crab` run the one-shot poses.

During a pose, `delayServicing()` and `pressingCheck()` call `server.handleClient()` and `dnsServer.processNextRequest()` instead of a bare `delay()`. That is why a stop press is seen in the middle of a step. `setServoAngle()` adds the per-servo subtrim, clamps to 0–180, writes the PWM pulse, then waits `motorCurrentDelay` milliseconds (default 20) while still servicing the network.

### Gamepad

A gamepad never reaches the ESP32. The page uses the browser Gamepad API, polls about every 80 ms, and issues the same `/cmd` requests as the on-screen buttons.

| Input | Command |
| --- | --- |
| Left stick or D-pad | `forward`, `backward`, `left`, `right` (release or stick-center sends stop) |
| A / Cross, Start | `stand`, `rest` |
| B, X, Y | `wave`, `dance`, `swim` |
| LB, RB, LT, RT | `point`, `pushup`, `bow`, `shake` |
| L3, R3, touchpad | `cute`, `freaky`, `worm` |
| Back, Home | stop |

The stick uses a dead zone of 0.5 and picks the stronger axis, so it drives one direction at a time.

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
| `GET /` | `handleRoot` | Controller page |
| any other non-API path | `handleNotFound` | Same page (captive portal) |
| `GET /cmd` | `handleCommandWeb` | Pose, walk, stop, or one servo |
| `GET /getSettings` | `handleGetSettings` | Read timing |
| `GET /setSettings` | `handleSetSettings` | Write timing |
| `GET /api/status` | `handleGetStatus` | Command and IP status |
| `POST /api/command` | `handleApiCommand` | Set `currentCommand` from JSON |
| `GET /api/wifi/scan` | `handleWifiScan` | Nearby 2.4 GHz networks |
| `POST /api/wifi/connect` | `handleWifiConnect` | Queue a station join |
| `GET /api/wifi/status` | `handleWifiStatus` | Join progress and address |

There is no authentication on these routes. Anyone on `Sesame-Controller`, or on the LAN after the robot joins a router, can send commands. The access-point password only gates who can join the robot’s own network.
