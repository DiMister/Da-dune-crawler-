# Firmware scripts

These scripts compile and upload `sesame-firmware-main` to a Lolin S2 Mini. Run them from the repository root. First-time Arduino CLI setup is in [docs/arduino-cli-setup.md](../docs/arduino-cli-setup.md).

`sesame_cli.py` is a helper imported by the other two scripts. Do not run it directly.

## Compile and upload

Compiles the sketch, then flashes the board. The COM port is detected automatically.

```bash
python scripts/compile_and_deploy.py
```

If more than one board is plugged in, or detection misses the port, pass it:

```bash
python scripts/compile_and_deploy.py --port COM3
```

Find the port with:

```bash
arduino-cli board list
```

## Upload only

Flashes the last successful compile. It does not rebuild, so use this only when the sketch has not changed since the last `compile_and_deploy.py` run.

```bash
python scripts/deploy.py
python scripts/deploy.py --port COM3
```

After either script finishes, press the RESET button on the board. The upload writes the image, then the S2 Mini stays in download mode until you reset it. The script still reports success when the flash hash is verified.

## Listen to the board

The firmware prints boot and control messages at **115200** baud. Press RESET first, then list the ports again. Native USB can show up as a new COM number after a flash.

```bash
arduino-cli board list
arduino-cli monitor -p COM3 -c baudrate=115200
```

Replace `COM3` with the address from `board list`. Leave this running while you use the robot. Stop it with Ctrl+C.

You should see the access point come up. The default network is `Sesame-Controller`, password `12345678`, address `192.168.4.1`.
