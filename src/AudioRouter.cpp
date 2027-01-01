#include "AudioRouter.h"

#include "Config.h"

void AudioRouter::begin() {
    pinMode(Config::PIN_AUDIO_MUX_SELECT, OUTPUT);
    select(AudioSource::FM, false);
}

bool AudioRouter::select(AudioSource source, bool bluetoothAvailable) {
    if (source == AudioSource::Bluetooth && !bluetoothAvailable) {
        return false;
    }
    source_ = source;
    digitalWrite(
        Config::PIN_AUDIO_MUX_SELECT,
        source_ == AudioSource::Bluetooth ? HIGH : LOW
    );
    return true;
}
