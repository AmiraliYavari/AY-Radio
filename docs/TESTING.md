# AY Radio — Test checklist

The repository has not yet been marked as hardware-verified. Run these checks on the target board before calling a stage physically complete.

## 1. Build

~~~bash
pio run
~~~

Expected: PlatformIO resolves U8g2 and compiles the esp32dev environment without errors.

## 2. Electrical checks

- Confirm the ESP32, OLED and RDA5807M share GND.
- Power the RDA5807M from 3.3V only; never apply 5V to its VCC.
- Confirm I2C pull-ups do not pull SDA/SCL above 3.3V.
- Power the KY-040 from 3.3V and connect button contacts to GND.
- Keep PAM8403 BTL speaker outputs isolated from GND.

## 3. Stage 1 — I2C

Open Serial Monitor at 115200 baud. Expected scan results include:
- OLED at 0x3C
- RDA5807M direct access at 0x11 and/or sequential access at 0x10

The firmware prints [STAGE 1] PASS only when both the OLED and tuner addresses are found.

## 4. Stage 2 — FM tuner

- Confirm [STAGE 2] PASS.
- Confirm the saved/default frequency is tuned.
- Rotate the encoder and verify 100 kHz increments.
- Press SCAN and verify a valid station is found.
- Check that the RSSI indicator changes when the antenna is moved.

Antenna quality and module variants affect seek sensitivity. Adjust the seek threshold and AUTO_SCAN_MIN_RSSI only after testing with the actual board.

## 5. Stage 3 — OLED

- Confirm the AY RADIO header and current frequency appear.
- Verify signal bars, mode, mute and seek indicators update.
- Disconnect the OLED only after powering down; the firmware should continue logging through Serial if the display is absent at boot.

## 6. Stage 4 — controls

- Turn the encoder slowly and quickly in both directions.
- Press and hold the encoder; verify short and long actions are not both emitted.
- Test MENU, FAV and SCAN.
- Confirm the KY-040 direction matches the labels. If it is reversed, swap CLK/DT or invert the transition direction.

## 7. Stage 5 — audio and NVS

- Verify volume changes from 0 through the configured ceiling.
- Verify mute/unmute does not change the stored volume.
- Save a favorite, reboot, and verify it remains available.
- Change frequency/volume several times quickly, wait for the save delay, then reboot and verify the last values are restored.
- Run Auto Scan and confirm no more than eight unique stations are stored.

## 8. Known limitations

- RDS text decoding is not included.
- Bluetooth Audio and I2S routing are not included.
- Hardware amplifier gain, RSSI threshold and antenna performance need physical calibration.
