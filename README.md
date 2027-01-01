![AY Radio Banner](docs/banner.jpeg)

# AY Radio — Generation 2

Smart FM radio firmware for ESP32. نسل دوم، گیرنده RDA5807M را با RDS، مدیریت هوشمند ایستگاه‌ها، رابط چندصفحه‌ای OLED، Wi-Fi، REST API، OTA، ساعت NTP، آلارم و Sleep Timer ترکیب می‌کند.

> این شاخه در مرحله پیاده‌سازی و اعتبارسنجی است. Build و تست سخت‌افزاری باید پیش از Release تأیید شوند. Bluetooth A2DP به‌صورت پیش‌فرض خاموش است و به DAC و Audio Mux خارجی نیاز دارد.

## قابلیت‌ها

| بخش | قابلیت |
|---|---|
| FM | 87.5–108.0 MHz، Seek و RSSI |
| RDS | PS، RadioText، PI و PTY |
| Station Manager | اسکن تا 24 ایستگاه، حذف تکراری‌ها و مرتب‌سازی بر اساس سیگنال |
| OLED UI | صفحات Home، Stations، RDS و System روی SSD1306 128×64 |
| Wi-Fi | اتصال Station Mode به شبکه کاربر |
| Web Dashboard | داشبورد موبایل/دسکتاپ با احراز هویت |
| REST API | کنترل فرکانس، Seek، صدا، منبع صوتی، Favorite، آلارم و Sleep |
| OTA | به‌روزرسانی Firmware روی شبکه محلی |
| Clock | ساعت NTP با Time Zone قابل تنظیم |
| Alarm / Sleep | آلارم روزانه و تایمر بی‌صداکردن |
| Bluetooth A2DP | مسیر اختیاری؛ نیازمند DAC I2S و سوئیچ آنالوگ |

## Stage plan

| Stage | خروجی | وضعیت |
|---|---|---|
| 1–5 | I2C، FM، OLED، Controls، Audio و NVS | کدنویسی انجام شده؛ تست برد لازم است |
| 6 | RDS Decoder و Station Manager | پیاده‌سازی اولیه؛ تست ایستگاه RDS لازم است |
| 7 | Wi-Fi، Dashboard و REST API | پیاده‌سازی شده؛ تست شبکه لازم است |
| 8 | OTA، NTP، Alarm و Sleep | پیاده‌سازی شده؛ تست شبکه و زمان لازم است |
| 9 | Bluetooth A2DP و Audio Routing | کد اختیاری؛ نیازمند DAC و Audio Mux |
| 10 | CI، سخت‌افزار و انتشار | باز |

## اتصالات اصلی

| قطعه | سیگنال | ESP32 |
|---|---|---:|
| OLED و RDA5807M | SDA / SCL | GPIO21 / GPIO22 |
| KY-040 | CLK / DT / SW | GPIO32 / GPIO33 / GPIO27 |
| MENU / FAV / SCAN | کلیدها | GPIO13 / GPIO14 / GPIO4 |
| Audio Mux Select | انتخاب ورودی صدا | GPIO18 |
| Bluetooth I2S | BCLK / WS / DATA | GPIO26 / GPIO25 / GPIO19 |

RDA5807M را فقط با 3.3V تغذیه کنید و مطمئن شوید Pull-up خطوط I2C پنج‌ولتی نیست. کلیدها یک سمت به GPIO و سمت دیگر به GND متصل می‌شوند.

جزئیات: [Hardware Guide](docs/HARDWARE.md).

## راه‌اندازی Wi-Fi

1. include/Secrets.example.h را به include/Secrets.h کپی کنید.
2. SSID، رمز Wi-Fi، رمز داشبورد و رمز OTA را با مقادیر قوی و متفاوت جایگزین کنید.
3. Time Zone را مطابق محل استفاده تنظیم کنید.
4. دستگاه را Build و Upload کنید.
5. Serial Monitor را روی 115200 قرار دهید و IP دستگاه را از لاگ بردارید.
6. از همان شبکه محلی IP را باز کنید و با حساب تنظیم‌شده وارد شوید.

include/Secrets.h در .gitignore قرار دارد؛ هرگز آن را Commit نکنید.

**امنیت:** داشبورد از HTTP Basic Authentication روی HTTP ساده استفاده می‌کند و ترافیک رمزنگاری نشده است. دستگاه را روی اینترنت منتشر نکنید، Port Forward نسازید و فقط در LAN مورداعتماد استفاده کنید. برای دسترسی بیرونی HTTPS یا VPN لازم است.

بدون Wi-Fi، دریافت FM و کنترل‌های فیزیکی همچنان کار می‌کنند؛ NTP، داشبورد و OTA در دسترس نخواهند بود.

## Build

Build معمولی (بدون Bluetooth):

~~~bash
pio run -e esp32dev
~~~

Build گزینه Bluetooth A2DP:

~~~bash
pio run -e esp32dev-bt
~~~

Upload نسخه معمولی:

~~~bash
pio run -e esp32dev --target upload
~~~

Serial Monitor:

~~~bash
pio device monitor --baud 115200
~~~

برای Bluetooth به ESP32 کلاسیک مانند ESP32-WROOM-32، DAC سازگار I2S مانند PCM5102 و Audio Mux آنالوگ نیاز است. بردهای ESP32-S2/S3/C3 را برای A2DP Classic فرض نکنید. نسخه Bluetooth را فقط پس از تکمیل مسیر سخت‌افزاری فعال کنید.

## کنترل‌ها

| ورودی | عملکرد |
|---|---|
| چرخش انکودر در Home | تغییر فرکانس |
| فشار کوتاه انکودر | تغییر حالت فرکانس/صدا؛ در صفحه Stations انتخاب ایستگاه |
| نگه‌داشتن انکودر | Mute / Unmute |
| MENU کوتاه | جابه‌جایی Home، Stations، RDS و System |
| MENU نگه‌داشته‌شده | Mute / Unmute |
| FAV کوتاه | ایستگاه Favorite بعدی؛ در صفحه System انتخاب FM/Bluetooth |
| FAV نگه‌داشته‌شده | ذخیره فرکانس فعلی |
| SCAN کوتاه | Seek رو به بالا |
| SCAN نگه‌داشته‌شده | Auto Scan |

مستندات API: [docs/API.md](docs/API.md). معماری و آزمون‌ها: [ARCHITECTURE](docs/ARCHITECTURE.md)، [TESTING](docs/TESTING.md).

## محدودیت‌های فعلی

- RDS در نسخه اولیه ASCII-oriented است؛ پشتیبانی کامل charsetهای توسعه‌یافته هنوز انجام نشده است.
- ساعت NTP جایگزین RTC باتری‌دار نیست؛ پس از قطع برق، همگام‌سازی شبکه لازم است.
- آلارم فقط وقتی دستگاه روشن و زمان معتبر است اجرا می‌شود؛ نمی‌تواند دستگاه کاملاً خاموش را روشن کند.
- Bluetooth به سخت‌افزار صوتی خارجی نیاز دارد و در Build پیش‌فرض فعال نیست.
- کالیبراسیون RF، نویز، تغذیه، تست OTA و سخت‌افزار هنوز باید انجام شوند.
