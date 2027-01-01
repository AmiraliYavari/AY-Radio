#include "RadioNetwork.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <WebServer.h>
#include <WiFi.h>
#include <cstdio>

#include "Audio.h"
#include "AudioRouter.h"
#include "BluetoothAudio.h"
#include "Clock.h"
#include "Config.h"
#include "Radio.h"
#include "StationManager.h"
#include "Storage.h"

#if defined(__has_include)
#  if __has_include("Secrets.h")
#    include "Secrets.h"
#    define AY_RADIO_HAS_SECRETS 1
#  else
#    define AY_RADIO_HAS_SECRETS 0
#  endif
#else
#  define AY_RADIO_HAS_SECRETS 0
#endif

#if !AY_RADIO_HAS_SECRETS
namespace Secrets {
static const char WIFI_SSID[] = "";
static const char WIFI_PASSWORD[] = "";
static const char WEB_USERNAME[] = "admin";
static const char WEB_PASSWORD[] = "";
static const char OTA_PASSWORD[] = "";
static const char TIMEZONE[] = "UTC0";
}
#endif

namespace {
const char kDashboard[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>AY Radio</title>
<style>
:root{color-scheme:dark;font-family:Inter,system-ui,sans-serif;background:#090b0f;color:#f4f6fb}
*{box-sizing:border-box}body{margin:0;padding:24px;max-width:760px;margin-inline:auto}
header{display:flex;justify-content:space-between;align-items:center;margin-bottom:22px}
h1{font-size:20px;letter-spacing:.08em;margin:0}.muted{color:#87909f;font-size:12px}
.panel{background:#121720;border:1px solid #252d3b;border-radius:16px;padding:18px;margin:12px 0}
.frequency{font-size:48px;font-weight:650;letter-spacing:-.05em;margin:10px 0}
.row{display:flex;gap:10px;align-items:center;flex-wrap:wrap}
button,input,select{background:#1b2431;color:#f4f6fb;border:1px solid #344155;border-radius:10px;padding:12px;font:inherit}
button{cursor:pointer}button.primary{background:#314b72;border-color:#587db1}
input[type=number]{width:130px} .stat{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.stat div{background:#0d121a;border-radius:10px;padding:12px}.stat b{display:block;font-size:18px;margin-top:6px}
#stations{display:grid;gap:8px}.station{display:flex;justify-content:space-between;align-items:center;width:100%;padding:10px;background:#0d121a;border-radius:9px;text-align:left}
</style>
</head>
<body>
<header><h1>AY RADIO</h1><span class="muted" id="network">CONNECTING</span></header>
<section class="panel">
  <div class="muted" id="station">FM RECEIVER</div>
  <div class="frequency" id="frequency">--.--</div>
  <div class="row">
    <input id="tune" type="number" min="8750" max="10800" step="10" value="9950">
    <button class="primary" onclick="tune()">Tune</button>
    <button onclick="seek('down')">Seek −</button>
    <button onclick="seek('up')">Seek +</button>
    <button onclick="scan()">Auto Scan</button>
  </div>
</section>
<section class="panel">
  <div class="stat">
    <div><span class="muted">SIGNAL</span><b id="rssi">--</b></div>
    <div><span class="muted">VOLUME</span><b id="volume">--</b></div>
    <div><span class="muted">CLOCK</span><b id="clock">--:--</b></div>
  </div>
  <p class="muted" id="text">No RDS text</p>
  <div class="row">
    <input id="vol" type="range" min="0" max="12" value="8" oninput="volume(this.value)">
    <button onclick="mute()">Mute</button>
    <select id="source" onchange="sourceChange(this.value)">
      <option value="fm">FM</option><option value="bluetooth">Bluetooth</option>
    </select>
    <button onclick="saveFavorite()">Save favorite</button>
  </div>
</section>
<section class="panel">
  <h3>Alarm &amp; Sleep</h3>
  <div class="row">
    <label><input id="alarmEnabled" type="checkbox"> Enable alarm</label>
    <input id="alarmHour" type="number" min="0" max="23" value="7" aria-label="Alarm hour">
    <input id="alarmMinute" type="number" min="0" max="59" value="0" aria-label="Alarm minute">
    <input id="alarmFrequency" type="number" min="8750" max="10800" step="10" value="9950" aria-label="Alarm frequency">
    <button onclick="saveAlarm()">Save alarm</button>
  </div>
  <div class="row">
    <input id="sleepMinutes" type="number" min="0" max="720" value="0" aria-label="Sleep timer minutes">
    <button onclick="setSleep()">Set sleep timer</button>
    <span class="muted" id="sleepStatus">Sleep timer off</span>
  </div>
</section>
<section class="panel">
  <h3>Scanned stations</h3><div id="stations"><span class="muted">No scan results yet</span></div>
</section>
<script>
async function api(path,method='GET',query=''){
  const r=await fetch(path+(query?'?'+query:''),{method,headers:{'Content-Type':'application/x-www-form-urlencoded'}});
  const body=await r.json();if(!r.ok)throw new Error(body.error||'Request failed');return body;
}
async function tune(){try{await api('/api/v1/radio/tune','POST','frequency='+encodeURIComponent(document.getElementById('tune').value));refresh()}catch(e){alert(e.message)}}
async function seek(direction){try{await api('/api/v1/radio/seek','POST','direction='+direction)}catch(e){alert(e.message)}}
async function scan(){try{await api('/api/v1/radio/scan','POST')}catch(e){alert(e.message)}}
async function volume(value){try{await api('/api/v1/audio/volume','POST','level='+value)}catch(e){}}
async function mute(){try{await api('/api/v1/audio/mute','POST','toggle=1');refresh()}catch(e){alert(e.message)}}
async function sourceChange(value){try{await api('/api/v1/audio/source','POST','source='+value)}catch(e){alert(e.message)}}
async function saveFavorite(){try{await api('/api/v1/favorites/add','POST');alert('Saved')}catch(e){alert(e.message)}}
async function saveAlarm(){
  const q=new URLSearchParams({
    enabled:String(document.getElementById('alarmEnabled').checked),
    hour:document.getElementById('alarmHour').value,
    minute:document.getElementById('alarmMinute').value,
    frequency:document.getElementById('alarmFrequency').value
  });
  try{await api('/api/v1/alarm','POST',q.toString());refresh()}catch(e){alert(e.message)}
}
async function setSleep(){
  try{
    await api('/api/v1/sleep','POST','minutes='+encodeURIComponent(document.getElementById('sleepMinutes').value));
    refresh();
  }catch(e){alert(e.message)}
}
async function refresh(){
  try{
    const s=await api('/api/v1/status');
    document.getElementById('network').textContent='ONLINE · '+s.ip;
    document.getElementById('frequency').textContent=s.frequency_mhz;
    document.getElementById('station').textContent=s.station_name||'FM RECEIVER';
    document.getElementById('rssi').textContent=s.rssi;
    document.getElementById('volume').textContent=s.volume+(s.muted?' · MUTED':'');
    document.getElementById('clock').textContent=s.time;
    document.getElementById('text').textContent=s.radio_text||'No RDS text';
    document.getElementById('source').value=s.audio_source;
    document.getElementById('vol').value=s.volume;
    document.getElementById('tune').value=s.frequency;
    if(document.activeElement.id!=='alarmEnabled')document.getElementById('alarmEnabled').checked=s.alarm_enabled;
    if(document.activeElement.id!=='alarmHour')document.getElementById('alarmHour').value=s.alarm_hour;
    if(document.activeElement.id!=='alarmMinute')document.getElementById('alarmMinute').value=s.alarm_minute;
    if(document.activeElement.id!=='alarmFrequency')document.getElementById('alarmFrequency').value=s.alarm_frequency;
    document.getElementById('sleepStatus').textContent=s.sleep_remaining>0?'Sleep in '+Math.ceil(s.sleep_remaining/60)+' min':'Sleep timer off';
    const list=await api('/api/v1/stations');
    const container=document.getElementById('stations');
    container.replaceChildren();
    if(!list.stations.length){
      const empty=document.createElement('span');empty.className='muted';empty.textContent='No scan results yet';container.appendChild(empty);
    }else{
      for(const x of list.stations){
        const row=document.createElement('button');row.type='button';row.className='station';
        const label=document.createElement('span');label.textContent=(x.name||'FM')+' · '+x.frequency_mhz;
        const signal=document.createElement('span');signal.textContent='RSSI '+String(x.rssi);
        row.append(label,signal);
        row.addEventListener('click',async()=>{try{await api('/api/v1/radio/tune','POST','frequency='+x.frequency);refresh()}catch(e){alert(e.message)}});
        container.appendChild(row);
      }
    }
  }catch(e){document.getElementById('network').textContent='OFFLINE';}
}
refresh();setInterval(refresh,2000);
</script>
</body></html>
)HTML";

String jsonEscape(const char* input) {
    String output;
    if (input == nullptr) return output;
    while (*input != '\0') {
        const unsigned char value = static_cast<unsigned char>(*input++);
        switch (value) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default:
                if (value >= 0x20) output += static_cast<char>(value);
                break;
        }
    }
    return output;
}

String formatFrequency(uint16_t frequency) {
    char value[12] = {};
    std::snprintf(
        value, sizeof(value), "%u.%02u",
        static_cast<unsigned>(frequency / 100),
        static_cast<unsigned>(frequency % 100)
    );
    return String(value);
}

String errorJson(const char* message) {
    return String("{\"error\":\"") + jsonEscape(message) + "\"}";
}
}

bool Network::begin(
    Radio& radio,
    Audio& audio,
    AudioRouter& audioRouter,
    BluetoothAudio& bluetooth,
    Clock& clock,
    StationManager& stations,
    Storage& storage,
    RadioSettings& settings
) {
    radio_ = &radio;
    audio_ = &audio;
    audioRouter_ = &audioRouter;
    bluetooth_ = &bluetooth;
    clock_ = &clock;
    stations_ = &stations;
    storage_ = &storage;
    settings_ = &settings;

    if (Secrets::WIFI_SSID[0] == '\0' ||
        Secrets::WIFI_PASSWORD[0] == '\0' ||
        Secrets::WEB_PASSWORD[0] == '\0' ||
        Secrets::OTA_PASSWORD[0] == '\0') {
        Serial.println("[NETWORK] Configure include/Secrets.h to enable Wi-Fi, API and OTA.");
        return false;
    }

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(Secrets::WIFI_SSID, Secrets::WIFI_PASSWORD);

    Serial.print("[NETWORK] Connecting");
    const uint32_t startedAt = millis();
    while (WiFi.status() != WL_CONNECTED &&
           millis() - startedAt < Config::WIFI_CONNECT_TIMEOUT_MS) {
        delay(250);
        Serial.print('.');
    }
    Serial.println();

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[NETWORK] Wi-Fi unavailable; local FM features remain active.");
        return false;
    }

    clock_->begin(Secrets::TIMEZONE);
    Serial.printf("[NETWORK] Connected: %s\n", WiFi.localIP().toString().c_str());
    return startServices();
}

bool Network::startServices() {
    if (started_ || WiFi.status() != WL_CONNECTED) {
        return started_;
    }

    ArduinoOTA.setHostname(Config::OTA_HOSTNAME);
    ArduinoOTA.setPassword(Secrets::OTA_PASSWORD);
    ArduinoOTA.onStart([]() {
        Serial.println("[OTA] Update started");
    });
    ArduinoOTA.onEnd([]() {
        Serial.println("\n[OTA] Update complete; restarting");
    });
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("[OTA] Error %u\n", static_cast<unsigned>(error));
    });
    ArduinoOTA.begin();

    if (server_ == nullptr) {
        server_ = new WebServer(Config::HTTP_PORT);
    }
    if (server_ == nullptr) {
        Serial.println("[NETWORK] Failed to allocate HTTP server.");
        return false;
    }
    if (!routesRegistered_) {
        registerRoutes();
        routesRegistered_ = true;
    }
    server_->begin();
    started_ = true;
    Serial.printf("[NETWORK] Dashboard: http://%s/\n",
        WiFi.localIP().toString().c_str());
    Serial.println("[NETWORK] ArduinoOTA enabled on the local network.");
    return true;
}

bool Network::connected() const {
    return started_ && WiFi.status() == WL_CONNECTED;
}

bool Network::consumeAutoScanRequest() {
    const bool requested = autoScanRequested_;
    autoScanRequested_ = false;
    return requested;
}

bool Network::authorize() {
    if (server_ == nullptr) return false;
    if (server_->authenticate(Secrets::WEB_USERNAME, Secrets::WEB_PASSWORD)) {
        return true;
    }
    server_->requestAuthentication();
    return false;
}

void Network::sendStatus() {
    if (!authorize()) return;

    RadioStatus status;
    radio_->readStatus(status);
    const RdsData& rds = radio_->rdsData();

    char timeText[8] = "--:--";
    clock_->format(timeText, sizeof(timeText));

    String json = "{";
    json += "\"frequency\":" + String(radio_->frequency()) + ",";
    json += "\"frequency_mhz\":\"" + formatFrequency(radio_->frequency()) + "\",";
    json += "\"rssi\":" + String(status.rssi) + ",";
    json += "\"stereo\":" + String(status.stereo ? "true" : "false") + ",";
    json += "\"station_valid\":" + String(status.stationValid ? "true" : "false") + ",";
    json += "\"station_name\":\"" + jsonEscape(rds.stationName) + "\",";
    json += "\"radio_text\":\"" + jsonEscape(rds.radioText) + "\",";
    json += "\"program_id\":" + String(rds.programId) + ",";
    json += "\"program_type\":" + String(rds.programType) + ",";
    json += "\"volume\":" + String(audio_->volume()) + ",";
    json += "\"muted\":" + String(audio_->muted() ? "true" : "false") + ",";
    json += "\"audio_source\":\"";
    json += audioRouter_->source() == AudioSource::Bluetooth ? "bluetooth" : "fm";
    json += "\",";
    json += "\"bluetooth_connected\":";
    json += bluetooth_->connected() ? "true" : "false";
    json += ",";
    json += "\"wifi_connected\":true,";
    json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
    json += "\"time\":\"" + String(timeText) + "\",";
    json += "\"time_valid\":" + String(clock_->isTimeValid() ? "true" : "false") + ",";
    json += "\"sleep_remaining\":" + String(clock_->sleepRemainingSeconds()) + ",";
    json += "\"alarm_enabled\":" + String(settings_->alarmEnabled ? "true" : "false") + ",";
    json += "\"alarm_hour\":" + String(settings_->alarmHour) + ",";
    json += "\"alarm_minute\":" + String(settings_->alarmMinute) + ",";
    json += "\"alarm_frequency\":" + String(settings_->alarmFrequency);
    json += "}";
    server_->send(200, "application/json", json);
}

void Network::sendStations() {
    if (!authorize()) return;

    String json = "{\"stations\":[";
    bool first = true;
    for (uint8_t i = 0; i < stations_->count(); ++i) {
        const StationInfo* station = stations_->at(i);
        if (station == nullptr) continue;
        if (!first) json += ",";
        first = false;
        json += "{";
        json += "\"frequency\":" + String(station->frequency) + ",";
        json += "\"frequency_mhz\":\"" + formatFrequency(station->frequency) + "\",";
        json += "\"rssi\":" + String(station->rssi) + ",";
        json += "\"program_id\":" + String(station->programId) + ",";
        json += "\"program_type\":" + String(station->programType) + ",";
        json += "\"name\":\"" + jsonEscape(station->name) + "\",";
        json += "\"radio_text\":\"" + jsonEscape(station->radioText) + "\"";
        json += "}";
    }
    json += "]}";
    server_->send(200, "application/json", json);
}

void Network::registerRoutes() {
    server_->on("/", HTTP_GET, [this]() {
        if (!authorize()) return;
        server_->send_P(200, "text/html; charset=utf-8", kDashboard);
    });

    server_->on("/api/v1/status", HTTP_GET, [this]() { sendStatus(); });
    server_->on("/api/v1/stations", HTTP_GET, [this]() { sendStations(); });

    server_->on("/api/v1/radio/tune", HTTP_POST, [this]() {
        if (!authorize()) return;
        const long frequency = server_->arg("frequency").toInt();
        if (frequency < Config::FM_MIN_FREQUENCY ||
            frequency > Config::FM_MAX_FREQUENCY ||
            ((frequency - Config::FM_REGISTER_BASE) % Config::FM_STEP) != 0 ||
            !radio_->setFrequency(static_cast<uint16_t>(frequency))) {
            server_->send(400, "application/json", errorJson("Invalid frequency or tuner unavailable"));
            return;
        }
        settings_->frequency = radio_->frequency();
        storage_->scheduleSave(*settings_, millis());
        server_->send(200, "application/json", "{\"ok\":true}");
    });

    server_->on("/api/v1/radio/seek", HTTP_POST, [this]() {
        if (!authorize()) return;
        const bool upward = server_->arg("direction") != "down";
        if (!radio_->startSeek(upward, false)) {
            server_->send(409, "application/json", errorJson("Seek could not start"));
            return;
        }
        server_->send(202, "application/json", "{\"ok\":true,\"status\":\"seeking\"}");
    });

    server_->on("/api/v1/radio/scan", HTTP_POST, [this]() {
        if (!authorize()) return;
        if (radio_->isSeeking()) {
            server_->send(409, "application/json", errorJson("Radio is already seeking"));
            return;
        }
        autoScanRequested_ = true;
        server_->send(202, "application/json", "{\"ok\":true,\"status\":\"scan_requested\"}");
    });

    server_->on("/api/v1/audio/volume", HTTP_POST, [this]() {
        if (!authorize()) return;
        const long level = server_->arg("level").toInt();
        if (level < 0 || level > Config::MAX_VOLUME) {
            server_->send(400, "application/json", errorJson("Volume out of range"));
            return;
        }
        audio_->setVolume(static_cast<uint8_t>(level));
        settings_->volume = audio_->volume();
        storage_->scheduleSave(*settings_, millis());
        bluetooth_->setVolume(audio_->muted()
            ? 0
            : static_cast<uint8_t>((level * 127L) / Config::MAX_VOLUME));
        server_->send(200, "application/json", "{\"ok\":true}");
    });

    server_->on("/api/v1/audio/mute", HTTP_POST, [this]() {
        if (!authorize()) return;
        const bool muted = server_->arg("toggle") == "1"
            ? !audio_->muted()
            : server_->arg("enabled") == "true";
        audio_->setMuted(muted);
        settings_->muted = muted;
        storage_->scheduleSave(*settings_, millis());
        server_->send(200, "application/json", "{\"ok\":true}");
    });

    server_->on("/api/v1/audio/source", HTTP_POST, [this]() {
        if (!authorize()) return;
        const String source = server_->arg("source");
        const AudioSource requested = source == "bluetooth"
            ? AudioSource::Bluetooth
            : AudioSource::FM;
        if (!audioRouter_->select(
                requested,
                bluetooth_->enabled() && bluetooth_->connected())) {
            server_->send(409, "application/json", errorJson("Bluetooth audio requires an enabled sink and connection"));
            return;
        }
        server_->send(200, "application/json", "{\"ok\":true}");
    });

    server_->on("/api/v1/favorites/add", HTTP_POST, [this]() {
        if (!authorize()) return;
        const uint16_t frequency = radio_->frequency();
        for (uint8_t i = 0; i < settings_->favoriteCount; ++i) {
            if (settings_->favorites[i] == frequency) {
                server_->send(409, "application/json", errorJson("Station already saved"));
                return;
            }
        }
        if (settings_->favoriteCount >= Config::MAX_FAVORITES) {
            server_->send(409, "application/json", errorJson("Favorites list is full"));
            return;
        }
        settings_->favorites[settings_->favoriteCount++] = frequency;
        storage_->scheduleSave(*settings_, millis());
        server_->send(200, "application/json", "{\"ok\":true}");
    });

    server_->on("/api/v1/alarm", HTTP_POST, [this]() {
        if (!authorize()) return;
        const long hour = server_->arg("hour").toInt();
        const long minute = server_->arg("minute").toInt();
        const long frequency = server_->arg("frequency").length() == 0
            ? settings_->frequency
            : server_->arg("frequency").toInt();
        const bool enabled = server_->arg("enabled") == "true";
        if (hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
            frequency < Config::FM_MIN_FREQUENCY ||
            frequency > Config::FM_MAX_FREQUENCY ||
            ((frequency - Config::FM_REGISTER_BASE) % Config::FM_STEP) != 0) {
            server_->send(400, "application/json", errorJson("Invalid alarm settings"));
            return;
        }
        settings_->alarmEnabled = enabled;
        settings_->alarmHour = static_cast<uint8_t>(hour);
        settings_->alarmMinute = static_cast<uint8_t>(minute);
        settings_->alarmFrequency = static_cast<uint16_t>(frequency);
        clock_->setAlarm(
            enabled,
            settings_->alarmHour,
            settings_->alarmMinute,
            settings_->alarmFrequency
        );
        storage_->scheduleSave(*settings_, millis());
        server_->send(200, "application/json", "{\"ok\":true}");
    });

    server_->on("/api/v1/sleep", HTTP_POST, [this]() {
        if (!authorize()) return;
        const long minutes = server_->arg("minutes").toInt();
        if (minutes < 0 || minutes > 720) {
            server_->send(400, "application/json", errorJson("Sleep timer must be 0..720 minutes"));
            return;
        }
        if (minutes == 0) {
            clock_->cancelSleepTimer();
        } else {
            clock_->setSleepTimer(static_cast<uint16_t>(minutes));
        }
        server_->send(200, "application/json", "{\"ok\":true}");
    });

    server_->onNotFound([this]() {
        if (!authorize()) return;
        server_->send(404, "application/json", errorJson("Endpoint not found"));
    });
}

void Network::update() {
    if (WiFi.status() != WL_CONNECTED) {
        if (started_) {
            ArduinoOTA.end();
            if (server_ != nullptr) {
                server_->stop();
            }
            started_ = false;
            Serial.println("[NETWORK] Wi-Fi disconnected; web and OTA listeners stopped.");
        }
        if (millis() - lastReconnectAt_ >= 15000) {
            lastReconnectAt_ = millis();
            if (Secrets::WIFI_SSID[0] != '\0') {
                WiFi.reconnect();
            }
        }
        return;
    }

    if (!started_) {
        if (clock_ != nullptr) {
            clock_->begin(Secrets::TIMEZONE);
        }
        startServices();
    }

    ArduinoOTA.handle();
    if (server_ != nullptr && started_) {
        server_->handleClient();
    }
}
