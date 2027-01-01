#include "Audio.h"

#include "Config.h"

void Audio::begin(
    IVolumeOutput* output,
    uint8_t initialVolume,
    bool initiallyMuted
) {
    output_ = output;
    setVolume(initialVolume);
    muted_ = initiallyMuted;
    apply();
}

void Audio::setVolume(uint8_t volume) {
    if (volume > Config::MAX_VOLUME) {
        volume = Config::MAX_VOLUME;
    }
    volume_ = volume;
    apply();
}

void Audio::volumeUp() {
    if (volume_ < Config::MAX_VOLUME) {
        setVolume(static_cast<uint8_t>(volume_ + 1));
    }
}

void Audio::volumeDown() {
    if (volume_ > 0) {
        setVolume(static_cast<uint8_t>(volume_ - 1));
    }
}

void Audio::setMuted(bool muted) {
    muted_ = muted;
    apply();
}

void Audio::toggleMute() {
    setMuted(!muted_);
}

void Audio::apply() {
    if (output_ == nullptr) {
        return;
    }
    output_->setOutputVolume(volume_);
    output_->setOutputMute(muted_);
}
