# AY Radio Gen2 — Hardware assembly

## Base pin map

| Device | Signal | GPIO |
|---|---|---:|
| SSD1306 OLED | SDA | 21 |
| SSD1306 OLED | SCL | 22 |
| RDA5807M | SDA | 21 |
| RDA5807M | SCL | 22 |
| KY-040 | CLK / DT / SW | 32 / 33 / 27 |
| MENU / FAV / SCAN | Push buttons | 13 / 14 / 4 |
| Status LED | LED | 2 |

Connect the other side of each push button to GND. Firmware configures button pins as INPUT_PULLUP.

## Power and I2C

- RDA5807M supply: 3.3V only (chip supply range: 2.7–3.3V).
- OLED and KY-040: 3.3V.
- I2C pull-ups must not exceed 3.3V.
- Share GND between ESP32, OLED, tuner and audio circuit.
- Start at 100 kHz I2C and keep wiring short.
- Direct access address: 0x11; sequential access address: 0x10.

## FM antenna

Connect a suitable antenna wire to the module ANT input if exposed. A wire around 75 cm is a practical starting point for the FM band, not a guarantee of optimal reception. Keep it away from switching regulators and digital wiring.

## Existing FM audio

For the one-speaker setup, RDA5807M LOUT feeds the amplifier line input and the firmware forces the tuner to mono.

PAM8403 outputs are bridge-tied (BTL). Connect a speaker only between L+ and L-. Never connect either speaker terminal to GND or join left/right outputs. Use a regulated supply and an appropriately rated speaker.

## Optional Gen2 Bluetooth audio path

Bluetooth is not enabled in the default build. It requires:

1. Original ESP32-WROOM-32 / ESP32 DevKit V1 with Bluetooth Classic.
2. I2S DAC module such as PCM5102.
3. Audio-grade analog source selector / multiplexer.
4. Existing amplifier and speaker.

### ESP32 I2S and mux pins

| Function | GPIO |
|---|---:|
| Bluetooth I2S BCLK | 26 |
| Bluetooth I2S WS/LRCLK | 25 |
| Bluetooth I2S DATA OUT | 19 |
| Audio mux select | 18 (LOW=FM, HIGH=Bluetooth) |

### Signal routing

- ESP32 GPIO26/25/19 → PCM5102 BCK/LRCK/DIN.
- PCM5102 analog output → one input of the analog source selector.
- RDA5807M LOUT → the other selector input.
- Selector output → amplifier line input.
- GPIO18 → selector control input.
- ESP32, tuner, DAC, selector and amplifier share common GND.

The selector must be suitable for analog audio and prevent both sources from being shorted together. Follow the selected part's supply, signal-range, enable and coupling-capacitor requirements. Add AC coupling where required by the component datasheets.

The current design is mono. The Bluetooth sink downmixes stereo to mono; route one DAC channel or a properly designed mono sum to the selector. Do not join DAC left and right outputs directly.

Default FM-only build:

~~~bash
pio run -e esp32dev
~~~

Optional A2DP build (only after installing DAC and mux):

~~~bash
pio run -e esp32dev-bt
~~~

## Wi-Fi / OTA

Create include/Secrets.h from include/Secrets.example.h and keep the local file out of Git. The HTTP dashboard uses Basic Authentication, and OTA uses a separate password.

HTTP is not encrypted. Do not forward the web port or expose it to the public internet. Use a trusted LAN or secure VPN/gateway.

## Bring-up order

1. Verify ESP32 and I2C with the tuner and OLED.
2. Verify FM tuning, RSSI and RDS before connecting audio switching.
3. Run the default FM-only firmware and confirm the amplifier route.
4. Configure Wi-Fi credentials and test dashboard/API authentication on a trusted LAN.
5. Test OTA with known-good firmware and reliable power; keep USB recovery available.
6. Only then add the DAC/mux, select the Bluetooth build and test at low volume.
