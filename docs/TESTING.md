# AY Radio Gen2 — Test checklist

No physical hardware test should be inferred from a successful code build. Mark each section after running it on the target device.

## 1. Build matrix

~~~bash
pio run -e esp32dev
pio run -e esp32dev-bt
~~~

The first environment must compile without enabling Bluetooth. The second additionally checks the A2DP/I2S source path. Bluetooth runtime testing still requires the DAC and analog mux.

## 2. Gen1 regression

- I2C scan finds OLED 0x3C and RDA5807M 0x10/0x11.
- Tune across 87.5–108.0 MHz in 100 kHz increments.
- Manual Seek finds stations and stops/wraps correctly at band limits.
- OLED Home page, encoder and all three buttons work.
- Volume and Mute behave independently.
- Favorites survive reboot.
- Auto Scan never clears persistent Favorites.

## 3. RDS

- Test on a strong station known to broadcast RDS.
- Confirm PI and PTY change when switching stations.
- Confirm the 8-character PS name assembles over group 0 segments.
- Confirm 2A and 2B RadioText assemble across segments.
- Move between stations with different PI values; stale PS/RT must clear.
- On weak reception, invalid blocks must not corrupt displayed text.
- On stations without RDS, normal FM operation must continue.

A blank RDS page is not necessarily a device failure if the station does not transmit RDS.

## 4. Station Manager / Auto Scan

- Auto Scan completes the full band without freezing the UI.
- Weak stations below the RSSI threshold are not saved.
- Duplicate frequencies/PI are not added repeatedly.
- At most 24 scan results are retained and sorted strongest-first.
- Favorites remain unchanged by scanning.
- Selecting a scan result tunes its frequency.

## 5. OLED and controls

- MENU cycles Home → Stations → RDS → System.
- Home shows frequency, signal, mode and volume/mute.
- Stations scrolls; encoder press tunes the highlighted station.
- RDS shows PS, PTY, PI and RT when available.
- System shows Wi-Fi, Bluetooth, alarm and sleep status.

## 6. Network dashboard and API

- Use Secrets.example.h to create ignored local include/Secrets.h.
- Connect to trusted Wi-Fi and check printed IP.
- Dashboard requests authentication; wrong credentials are rejected.
- Verify GET /api/v1/status and GET /api/v1/stations.
- Verify tune rejects invalid/off-step frequencies.
- Verify seek/scan requests and error statuses.
- Verify volume rejects values outside 0..MAX_VOLUME.
- Test mute, source selection, favorites, alarm and sleep routes.
- Restart the router; routes must not be registered repeatedly.
- FM and physical controls continue when Wi-Fi is unavailable.

Do not expose HTTP Basic Authentication to the public internet.

## 7. OTA

- Upload a known-good build over USB first.
- Connect Wi-Fi and confirm ArduinoOTA is available.
- Upload a test firmware over OTA with the OTA password.
- Verify reboot and normal operation.
- Keep USB recovery available; test interruption/power-loss before relying on OTA.

## 8. Clock, alarm and sleep

- Verify NTP time becomes valid after network connection.
- Verify timezone and daylight-saving configuration.
- Set an alarm one or two minutes ahead; verify one trigger and station tuning.
- Reboot; verify alarm settings persist.
- Set a short sleep timer; verify mute at expiry.
- After power cycle, confirm time resynchronizes because no battery-backed RTC is installed.

## 9. Optional Bluetooth hardware

- Confirm original ESP32 with Bluetooth Classic.
- Wire PCM5102 and analog selector to their datasheets.
- Verify selector supply, logic level, analog signal range and coupling.
- Build esp32dev-bt, pair a phone and stream audio.
- Confirm mono downmix and FM/Bluetooth source changes.
- Disconnect Bluetooth; confirm source returns to FM.
- Test volume for clipping, noise and resets.

## 10. Release gate

A stable Gen2 release requires both CI builds green, no credentials committed, I2C/tuner/OLED/control regression passed, RDS tested against real broadcasts, dashboard auth and OTA tested, alarm/sleep verified, and Bluetooth tested if its external audio path is installed.
