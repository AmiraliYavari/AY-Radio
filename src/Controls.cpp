#include "Controls.h"

#include "Config.h"

namespace {
constexpr int8_t kEncoderTransitions[16] = {
    0, -1, 1, 0,
    1, 0, 0, -1,
    -1, 0, 0, 1,
    0, 1, -1, 0
};
}

void Controls::initializeButton(
    ButtonState& button,
    int pin,
    ControlEvent shortEvent,
    ControlEvent longEvent
) {
    button.pin = pin;
    pinMode(pin, INPUT_PULLUP);

    const bool pressed = digitalRead(pin) == LOW;
    button.stablePressed = pressed;
    button.lastRawPressed = pressed;
    button.longPressSent = false;
    button.lastChangeAt = millis();
    button.pressedAt = pressed ? millis() : 0;
    button.shortEvent = shortEvent;
    button.longEvent = longEvent;
}

void Controls::begin() {
    initializeButton(
        encoderButton_,
        Config::PIN_ENC_SW,
        ControlEvent::EncoderShort,
        ControlEvent::EncoderLong
    );
    initializeButton(
        menuButton_,
        Config::PIN_BTN_MENU,
        ControlEvent::MenuShort,
        ControlEvent::MenuLong
    );
    initializeButton(
        favoriteButton_,
        Config::PIN_BTN_FAV,
        ControlEvent::FavoriteShort,
        ControlEvent::FavoriteLong
    );
    initializeButton(
        scanButton_,
        Config::PIN_BTN_SCAN,
        ControlEvent::ScanShort,
        ControlEvent::ScanLong
    );

    pinMode(Config::PIN_ENC_CLK, INPUT_PULLUP);
    pinMode(Config::PIN_ENC_DT, INPUT_PULLUP);
    previousEncoderState_ = static_cast<uint8_t>(
        (digitalRead(Config::PIN_ENC_CLK) << 1) |
        digitalRead(Config::PIN_ENC_DT)
    );
    encoderAccumulator_ = 0;
}

ControlEvent Controls::pollButton(ButtonState& button, uint32_t now) {
    const bool rawPressed = digitalRead(button.pin) == LOW;

    if (rawPressed != button.lastRawPressed) {
        button.lastRawPressed = rawPressed;
        button.lastChangeAt = now;
    }

    if (rawPressed != button.stablePressed &&
        now - button.lastChangeAt >= Config::BUTTON_DEBOUNCE_MS) {
        button.stablePressed = rawPressed;

        if (button.stablePressed) {
            button.pressedAt = now;
            button.longPressSent = false;
        } else if (!button.longPressSent) {
            return button.shortEvent;
        }
    }

    if (button.stablePressed &&
        !button.longPressSent &&
        now - button.pressedAt >= Config::BUTTON_LONG_PRESS_MS) {
        button.longPressSent = true;
        return button.longEvent;
    }

    return ControlEvent::None;
}

ControlEvent Controls::poll() {
    const uint32_t now = millis();

    const uint8_t currentState = static_cast<uint8_t>(
        (digitalRead(Config::PIN_ENC_CLK) << 1) |
        digitalRead(Config::PIN_ENC_DT)
    );

    const uint8_t transitionIndex = static_cast<uint8_t>(
        (previousEncoderState_ << 2) | currentState
    );
    encoderAccumulator_ += kEncoderTransitions[transitionIndex];
    previousEncoderState_ = currentState;

    if (encoderAccumulator_ >= 4) {
        encoderAccumulator_ = 0;
        return ControlEvent::RotateClockwise;
    }
    if (encoderAccumulator_ <= -4) {
        encoderAccumulator_ = 0;
        return ControlEvent::RotateCounterClockwise;
    }

    const ControlEvent encoder = pollButton(encoderButton_, now);
    const ControlEvent menu = pollButton(menuButton_, now);
    const ControlEvent favorite = pollButton(favoriteButton_, now);
    const ControlEvent scan = pollButton(scanButton_, now);

    if (encoder != ControlEvent::None) return encoder;
    if (menu != ControlEvent::None) return menu;
    if (favorite != ControlEvent::None) return favorite;
    return scan;
}
