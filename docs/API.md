# AY Radio Gen2 — REST API

The web server runs on the ESP32 local Wi-Fi address on TCP port 80. All routes, including the dashboard, use HTTP Basic Authentication configured in include/Secrets.h.

**Important:** this API uses plain HTTP, not HTTPS. Keep it on a trusted LAN. Do not expose port 80 through router port forwarding or directly to the public internet.

## Authentication

Create include/Secrets.h from include/Secrets.example.h. Requests must use the configured username and password.

~~~bash
curl -u admin:YOUR_WEB_PASSWORD http://AY_RADIO_IP/api/v1/status
~~~

## Read endpoints

| Method | Path | Purpose |
|---|---|---|
| GET | /api/v1/status | Frequency, RSSI, station/RDS, audio, Bluetooth, network and clock state |
| GET | /api/v1/stations | Current RAM scan directory, sorted by signal |

## Control endpoints

POST arguments are form arguments. Frequency and volume ranges are validated.

| Method | Path | Arguments | Purpose |
|---|---|---|---|
| POST | /api/v1/radio/tune | frequency=9950 | Tune to 99.50 MHz |
| POST | /api/v1/radio/seek | direction=up or down | Start manual seek |
| POST | /api/v1/radio/scan | none | Request non-blocking Auto Scan |
| POST | /api/v1/audio/volume | level=0..12 | Set volume |
| POST | /api/v1/audio/mute | toggle=1 or enabled=true/false | Toggle/set mute |
| POST | /api/v1/audio/source | source=fm or bluetooth | Select audio input; BT requires connected sink |
| POST | /api/v1/favorites/add | none | Save current frequency |
| POST | /api/v1/alarm | enabled, hour, minute, optional frequency | Configure daily alarm |
| POST | /api/v1/sleep | minutes=0..720 | Set timer; zero cancels |

## Examples

Tune:

~~~bash
curl -u admin:YOUR_WEB_PASSWORD -X POST -d "frequency=9950" http://AY_RADIO_IP/api/v1/radio/tune
~~~

Set volume:

~~~bash
curl -u admin:YOUR_WEB_PASSWORD -X POST -d "level=6" http://AY_RADIO_IP/api/v1/audio/volume
~~~

Set alarm for 07:30 at 99.50 MHz:

~~~bash
curl -u admin:YOUR_WEB_PASSWORD -X POST -d "enabled=true&hour=7&minute=30&frequency=9950" http://AY_RADIO_IP/api/v1/alarm
~~~

Start a 30-minute sleep timer:

~~~bash
curl -u admin:YOUR_WEB_PASSWORD -X POST -d "minutes=30" http://AY_RADIO_IP/api/v1/sleep
~~~

## Response conventions

Successful immediate actions return HTTP 200 and {"ok":true}. Seek/scan requests return HTTP 202 because the radio operation continues asynchronously. Invalid values return HTTP 400. Busy/unavailable operations return HTTP 409. Unauthenticated requests receive an HTTP authentication challenge.

## Field notes

- Frequency uses 10 kHz units: 9950 means 99.50 MHz.
- RSSI is relative, not dBm.
- Stations is a RAM scan directory, separate from persistent Favorites.
- time_valid=false means NTP has not synchronized a usable wall clock.
- Bluetooth selection is rejected unless optional A2DP is enabled and a phone is connected.
- Sleep timer is volatile. Alarm settings persist, but after power loss time requires NTP.
