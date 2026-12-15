# HTTP API contract

The ESP32 is the server. Clients call it on port 80. On the robot access point the base URL is `http://192.168.4.1`. After the board joins another network, the same routes are also served on that network's address.

There is no authentication. The access-point password only decides who can join `Sesame-Controller`.

Handlers answer as soon as they have written state. `200` means the request was accepted. It does not mean a walk or pose has finished.

Motion shares one slot, `currentCommand`. A new command overwrites it. The main loop reads that string and runs the matching sequence. Walk and turn sequences keep running only while the slot still holds their direction. `pressingCheck()` stands the robot and returns when the slot changes.

## Commands

These strings are what `go`, `pose`, and `POST /api/command` write into `currentCommand`. The firmware does not reject unknown strings. An unknown value stays in the slot and the loop does nothing until something else replaces it.

| Command | Motion |
| --- | --- |
| `forward` | Walk forward until the slot changes |
| `backward` | Walk backward until the slot changes |
| `left` | Turn left until the slot changes |
| `right` | Turn right until the slot changes |
| `stop` | Clear the slot. Accepted by `POST /api/command` only. `GET /cmd` clears the slot with `stop` as a query flag, not as this string |
| `rest` | One rest pose, then the pose clears the slot |
| `stand` | One stand pose, then the pose clears the slot |
| `wave`, `dance`, `swim`, `point`, `pushup`, `bow`, `cute`, `freaky`, `worm`, `shake`, `shrug`, `dead`, `crab` | One pose, then that pose clears the slot |

`GET /cmd?go=stop` does not clear the slot. It stores the word `stop`, which the loop does not handle. Send `GET /cmd?stop=1` or `POST /api/command` with `"command":"stop"`.

## `GET /cmd`

Sets the command slot or moves one servo. Query arguments are checked in this order, and the first match wins:

1. `pose` is present. Slot becomes the argument value. `200` body `OK`.
2. `go` is present. Slot becomes the argument value. `200` body `OK`.
3. `stop` is present. The value is ignored. Slot becomes empty. `200` body `OK`.
4. Both `motor` and `value` are present. Moves that servo now. Does not change the slot.
5. Otherwise `400` body `Bad Args`.

`pose` wins over `go` and `stop` when more than one is present.

Responses are `text/plain` and include `Access-Control-Allow-Origin: *`, so a page hosted on another origin (the laptop drive page) can call this route. `GET` with no custom headers does not trigger a preflight.

### Servo move

`value` is the angle in degrees, from 0 to 180. `motor` is either a 1-based index or a servo name.

| `motor` | Servo | Index written |
| --- | --- | --- |
| `1` or `R1` | Front-right sweep | 0 |
| `2` or `R2` | Rear-right sweep | 1 |
| `3` or `L1` | Front-left sweep | 2 |
| `4` or `L2` | Rear-left sweep | 3 |
| `5` or `R4` | Rear-right lift | 4 |
| `6` or `R3` | Front-right lift | 5 |
| `7` or `L3` | Front-left lift | 6 |
| `8` or `L4` | Rear-left lift | 7 |

A numeric `motor` from 1 to 8 is used first. Names are the fallback, so `R1` is not read as the number 0. The written angle is `value` plus that servo's subtrim, clamped to 0–180.

`200` body `OK` after the pulse is written. `400` body `Invalid motor or angle` when the motor is unknown or `value` is outside 0–180.

```
GET /cmd?go=forward
GET /cmd?stop=1
GET /cmd?pose=stand
GET /cmd?motor=1&value=90
GET /cmd?motor=L3&value=0
```

## `POST /api/command`

Writes the command slot from a raw body. The handler is not a JSON parser. It searches the body for the exact text `"command":"` or `"command": "` (one space after the colon), then takes the characters up to the next double quote.

`Content-Type` is not checked. Other JSON whitespace, single quotes, and a command value that is not a string are rejected as a missing field.

| Status | Body | When |
| --- | --- | --- |
| 200 | `{"status":"ok","message":"Command executed"}` | Field found, value is not `stop`. Slot becomes that value |
| 200 | `{"status":"ok","message":"Command stopped"}` | Value is `stop`. Slot becomes empty |
| 400 | `{"error":"Missing command field"}` | Neither search string is present |
| 400 | `{"error":"Invalid command format"}` | The value quotes do not parse |
| 405 | `{"error":"Method not allowed"}` | Method is not POST |

```
POST /api/command
{"command":"forward"}
```

```
POST /api/command
{"command":"stop"}
```

## `GET /api/status`

Returns the slot and the addresses. `application/json`.

```json
{
  "currentCommand": "forward",
  "networkConnected": false,
  "apIP": "192.168.4.1"
}
```

`currentCommand` is empty when the robot is idle. `networkIP` is added only when `networkConnected` is true. The command string is inserted raw, so a value containing `"` would produce invalid JSON. The command names in the table above do not.

## `GET /getSettings`

Returns the timing values. `application/json`.

```json
{
  "frameDelay": 100,
  "walkCycles": 10,
  "motorCurrentDelay": 20
}
```

| Field | Default | Effect |
| --- | --- | --- |
| `frameDelay` | 100 | Milliseconds between gait frames. `pressingCheck()` waits this long and still reads new HTTP requests during the wait |
| `motorCurrentDelay` | 20 | Milliseconds after each servo pulse |
| `walkCycles` | 10 | Stored and returned. No gait reads it. Walk length is how long the direction stays in the slot |

## `GET /setSettings`

Updates whichever of `frameDelay`, `walkCycles`, and `motorCurrentDelay` are present. Omitted fields stay as they are. Values are parsed with `toInt()`. There is no range check. A missing number becomes 0. Always `200` body `OK`, including when no known arguments are present.

```
GET /setSettings?frameDelay=100&motorCurrentDelay=20
```

## `GET /api/wifi/scan`

Starts or reports an async scan of 2.4 GHz networks. Call it again about once a second until the array arrives.

While a scan is running, or while a connect attempt is in progress, the body is:

```json
{"scanning": true}
```

When the scan finishes, the body is a JSON array. The list is not sorted or de-duplicated. `rssi` is signal strength in dBm. `secure` is false only for an open network.

```json
[
  {"ssid": "example", "rssi": -61, "secure": true}
]
```

If the radio was access-point only, the station interface is turned on for the scan and turned back off afterward, unless a connect was requested or the station is already associated.

## `POST /api/wifi/connect`

Queues a join. It does not wait for the association. The password is kept in RAM until the attempt finishes and is not written to flash.

Fields are form fields named `ssid` and `password`, not a JSON body. An empty password is allowed.

| Status | Body | When |
| --- | --- | --- |
| 200 | `{"success":true,"pending":true}` | Queued. Poll `GET /api/wifi/status` |
| 400 | `{"success":false,"error":"SSID required"}` | `ssid` is missing or empty |
| 405 | `{"success":false,"error":"Method not allowed"}` | Method is not POST |
| 409 | `{"success":false,"error":"Connection attempt already in progress"}` | A previous attempt is still queued or connecting |

The attempt starts about 300 ms later so this response can leave before the radio may change channel. It gives up after 15 seconds. Failure reasons reported later by `GET /api/wifi/status` are `Network not found`, `Wrong password or connection rejected`, and `Connection timed out`.

The access point stays up (`WIFI_AP_STA`) during the join. Clients on `Sesame-Controller` can drop while the channel changes.

## `GET /api/wifi/status`

Station link, as seen at request time. `connected` follows `WiFi.status()`, which can differ from `networkConnected` in `GET /api/status` for a few seconds after the link changes.

Idle and not joined:

```json
{"connected": false, "connecting": false}
```

Join in progress (`connecting` is true while the attempt is queued or running):

```json
{"connected": false, "connecting": true}
```

After a failed attempt, `lastError` is present until the next attempt clears it:

```json
{"connected": false, "connecting": false, "lastError": "Connection timed out"}
```

Joined:

```json
{
  "connected": true,
  "connecting": false,
  "ssid": "example",
  "ip": "192.168.1.50",
  "host": "sesame-robot.local",
  "mdns": true,
  "rssi": -58
}
```

`host` is always `sesame-robot.local`. `mdns` is whether the responder started. `rssi` is the station signal in dBm.

## Other routes

| Request | Result |
| --- | --- |
| `GET /` | `404` `text/plain` `Not found`. The board does not serve a page |
| Any other path not under `/api/` | `404` `text/plain` `Not found` |
| Any other path under `/api/` | `404` `{"error":"Not found"}` |

A name that does not exist under `/api/` must not be treated as success. The drive page is the Vite app in `app/`, hosted on the laptop or in the Android package, and it calls this API at `http://192.168.4.1`. How to run that page is in `app/README.md`.
