#include "BluetoothAudio.h"

#if AY_ENABLE_BLUETOOTH
#include <BluetoothA2DPSink.h>
#include <ESP_I2S.h>

class BluetoothAudio::Impl {
public:
    I2SClass i2s;
    BluetoothA2DPSink sink;
};

BluetoothAudio* BluetoothAudio::instance_ = nullptr;

void BluetoothAudio::onAudioData(const uint8_t* data, uint32_t length) {
    if (instance_ == nullptr || instance_->impl_ == nullptr ||
        data == nullptr || length == 0) return;
    instance_->impl_->i2s.write(data, static_cast<size_t>(length));
}

bool BluetoothAudio::begin() {
    if (started_) return true;
    if (impl_ == nullptr) impl_ = new Impl();
    if (impl_ == nullptr) return false;

    impl_->i2s.setPins(
        Config::PIN_BT_I2S_BCLK,
        Config::PIN_BT_I2S_WS,
        Config::PIN_BT_I2S_DATA
    );
    if (!impl_->i2s.begin(
            I2S_MODE_STD,
            44100,
            I2S_DATA_BIT_WIDTH_16BIT,
            I2S_SLOT_MODE_STEREO)) return false;

    instance_ = this;
    impl_->sink.set_mono_downmix(true);
    impl_->sink.set_stream_reader(&BluetoothAudio::onAudioData, false);
    impl_->sink.set_auto_reconnect(true);
    impl_->sink.start(Config::BLUETOOTH_DEVICE_NAME);
    started_ = true;
    return true;
}

void BluetoothAudio::update() {}

bool BluetoothAudio::enabled() const { return started_; }

bool BluetoothAudio::connected() const {
    return started_ && impl_ != nullptr &&
        impl_->sink.get_connection_state() == ESP_A2D_CONNECTION_STATE_CONNECTED;
}

void BluetoothAudio::setVolume(uint8_t volume) {
    if (started_ && impl_ != nullptr) impl_->sink.set_volume(volume);
}

#else

bool BluetoothAudio::begin() { return false; }
void BluetoothAudio::update() {}
bool BluetoothAudio::enabled() const { return false; }
bool BluetoothAudio::connected() const { return false; }
void BluetoothAudio::setVolume(uint8_t volume) { (void)volume; }

#endif
