# AY Radio — Hardware assembly

## Pin map

| Device | Signal | ESP32 |
|---|---|---:|
| SSD1306 OLED | SDA | GPIO21 |
| SSD1306 OLED | SCL | GPIO22 |
| RDA5807M | SDA | GPIO21 |
| RDA5807M | SCL | GPIO22 |
| KY-040 | CLK | GPIO32 |
| KY-040 | DT | GPIO33 |
| KY-040 | SW | GPIO27 |
| MENU push button | One contact | GPIO13 |
| FAV push button | One contact | GPIO14 |
| SCAN push button | One contact | GPIO4 |
| Status LED | On-board LED | GPIO2 |

The other contact of each push button connects to GND. Firmware configures the button pins with INPUT_PULLUP, so a press pulls the input LOW.

## Power and I2C

- Power the RDA5807M from 3.3V only. Its specified supply range is 2.7–3.3V.
- Power the OLED and KY-040 from 3.3V. Do not allow any I2C pull-up to drive SDA or SCL above 3.3V.
- ESP32, OLED, tuner, encoder and amplifier must share a common ground.
- Keep the I2C wiring short and use a stable 3.3V supply. The firmware starts I2C at 100 kHz.
- The tuner exposes direct-register I2C access at 0x11 and sequential access at 0x10.

## FM antenna

Connect an antenna wire to the module ANT input where that pin is provided. A wire around 75 cm is a practical starting point for the FM band; reception depends on placement, orientation, nearby noise and the module layout. Keep the antenna away from switching regulators and digital wiring.

## Audio amplifier

The one-speaker configuration in this firmware forces the tuner to mono and uses the RDA5807M LOUT output:

- RDA5807M LOUT -> PAM8403 left-channel input.
- RDA5807M GND -> PAM8403 GND.
- PAM8403 supply -> regulated 5V supply, with a 470–1000 uF capacitor close to the amplifier supply pins as a starting point.
- If the amplifier board does not already provide input coupling, add a suitable series coupling capacitor (for example 1 uF) in the audio input path.

PAM8403 outputs are bridge-tied (BTL). Connect the speaker only between L+ and L-. Do not connect either speaker terminal to GND, and do not join the left and right outputs together.

Set the amplifier gain and firmware volume ceiling with the actual speaker. A high PAM8403 gain can clip even when the tuner output is not at maximum.

## Bring-up order

1. Test the ESP32 and I2C bus before connecting the amplifier.
2. Confirm OLED and tuner addresses in Serial Monitor.
3. Verify tuning and RSSI before connecting the audio amplifier.
4. Connect the amplifier only after confirming the common ground and supply polarity.
5. Increase volume gradually and check for clipping, interference and unexpected reset behavior.
