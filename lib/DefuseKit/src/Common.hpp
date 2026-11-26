#ifndef COMMON_HPP
#define COMMON_HPP

#include <Arduino.h>
#include <stdint.h>

#define u8 uint8_t
#define u16 uint16_t
#define u32 uint32_t

constexpr u32 BAUD_RATE = 19200;

enum class Exception : u8
{
    NONE = 0,
    TIMEOUT,
    INVALID_GET,
    INVALID_SET,
    INVALID_BOMB_SETUP,
    INVALID_ROUTINE,
    OUT_OF_MEMORY,
};

enum class Flags : u16
{
    STRIKE = 1 << 0,
    DETONATE = 1 << 1,
    SOLVE = 1 << 2
};

enum class ModuleType : u8
{
    NONE = 0,
    NORMAL,
    NEEDY,
    DECORATIVE
};

#endif