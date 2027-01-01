#pragma once

#include <Arduino.h>

enum class ControlEvent : uint8_t {
    None,
    RotateClockwise,
    RotateCounterClockwise,
    EncoderShort,
    EncoderLong,
    MenuShort,
    MenuLong,
    FavoriteShort,
    FavoriteLong,
    ScanShort,
    ScanLong
};

class Controls {
public:
    void begin();
    ControlEvent poll();

private:
    struct ButtonState {
        int pin = -1;
        bool stablePressed = false;
        bool lastRawPressed = false;
        bool longPressSent = false;
        uint32_t lastChangeAt = 0;
        uint32_t pressedAt = 0;
        ControlEvent shortEvent = ControlEvent::None;
        ControlEvent longEvent = ControlEvent::None;
    };

    void initializeButton(
        ButtonState& button,
        int pin,
        ControlEvent shortEvent,
        ControlEvent longEvent
    );
    ControlEvent pollButton(ButtonState& button, uint32_t now);

    ButtonState encoderButton_;
    ButtonState menuButton_;
    ButtonState favoriteButton_;
    ButtonState scanButton_;

    uint8_t previousEncoderState_ = 0;
    int8_t encoderAccumulator_ = 0;
};
