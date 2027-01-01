#pragma once

// Copy this file to Secrets.h. Never commit Secrets.h.
namespace Secrets {
static const char WIFI_SSID[] = "YOUR_WIFI_SSID";
static const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// Used for HTTP Basic Authentication on the dashboard and REST API.
static const char WEB_USERNAME[] = "admin";
static const char WEB_PASSWORD[] = "REPLACE_WITH_A_LONG_RANDOM_PASSWORD";

// Used by ArduinoOTA. Use a different strong password from WEB_PASSWORD.
static const char OTA_PASSWORD[] = "REPLACE_WITH_ANOTHER_LONG_RANDOM_PASSWORD";

// POSIX TZ string. Example: Central European Time with daylight-saving rules.
static const char TIMEZONE[] = "CET-1CEST,M3.5.0,M10.5.0/3";
}
