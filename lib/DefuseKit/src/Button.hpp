#ifndef BUTTON_HPP
#define BUTTON_HPP

#include "Common.hpp"

typedef void (*BtnPressed)();
typedef void (*BtnReleased)();

class Button
{
public:
    explicit Button(u8 pin, u16 debounceMs = 50, bool activeState = LOW)
        : _pin(pin),
          _debounceMs(debounceMs),
          _isPressed(false),
          _lastRawState(false),
          _activeState(activeState) {}

    BtnPressed onPressed = []{};
    BtnReleased onReleased = []{};

    void begin() const
    {
        if (_activeState == LOW)
        {
            pinMode(_pin, INPUT_PULLUP);
        }
        else
        {
            pinMode(_pin, INPUT);
        }
    }

    void update()
    {
        bool rawState = digitalRead(_pin);
        if (_activeState == LOW)
        {
            rawState = !rawState;
        }

        const u32 now = millis();

        if (rawState != _lastRawState)
        {
            _lastRawState = rawState;
            _lastDebounceTime = now;
        }

        if (now - _lastDebounceTime >= _debounceMs)
        {
            if (rawState != _isPressed)
            {
                _isPressed = rawState;

                if (_isPressed)
                {
                    onPressed();
                    _pressTimestamp = now;
                }
                else
                {
                    onReleased();
                }
            }
        }
    }

    bool down() const
    {
        return _isPressed;
    }

    u32 pressTime() const
    {
        return _pressTimestamp;
    }

    u32 heldTime() const
    {
        return millis() - _pressTimestamp;
    }

private:
    u8 _pin;
    u16 _debounceMs;

    u32 _pressTimestamp = 0;
    u32 _lastDebounceTime = 0;

    bool _isPressed : 1;
    bool _lastRawState : 1;
    bool _activeState : 1;
};

#endif