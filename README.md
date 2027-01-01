![Banner](docs/banner.jpeg)
# AY-Radio

Firmware رادیوی FM با ESP32 (نام دستگاه: AY Radio). وضعیت فعلی: **مرحله ۱ (راه‌اندازی ESP32 و I2C)**.

## اجرا

1. در VS Code افزونه PlatformIO IDE را نصب کنید.
2. File > Open Folder و پوشه `radio-nima` را باز کنید.
3. برد را با کابل USB دیتا وصل کنید.
4. دکمه Upload و سپس Serial Monitor را بزنید (115200).

بار اول PlatformIO ابزارهای ESP32 را دانلود می‌کند و اینترنت لازم است.

## سیم‌کشی

| ماژول | VCC | GND | SDA | SCL |
|---|---|---|---|---|
| OLED SSD1306 | 3V3 | GND | GPIO21 | GPIO22 |
| RDA5807M | 3V3 (نه 5V) | GND | GPIO21 | GPIO22 |

## نتیجه موفق

آدرس‌های `0x3C` و `0x10` / `0x11` و پیام `>>> STAGE 1 PASSED <<<`.

جزئیات بیشتر: `docs/ARCHITECTURE.md`
