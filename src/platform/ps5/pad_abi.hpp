// ps5-homebrew-ui - DualSense profiles, pointer motion, scrolling and tactile feedback.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>

namespace hui::ps5
{

// scePadRead sample layout (120 bytes), as typed in ProsperoLight.
struct RawPadSample
{
    std::uint32_t buttons;
    std::uint8_t left_x;
    std::uint8_t left_y;
    std::uint8_t right_x;
    std::uint8_t right_y;
    std::uint8_t l2;
    std::uint8_t r2;
    std::uint8_t reserved0[30];
    float angular[3];
    std::uint8_t contacts, padding[7];
    struct Contact
    {
        std::uint16_t x, y;
        std::uint8_t id, pad[3];
    } fingers[2];
    std::int32_t connected;
    std::uint64_t timestamp_us;
    std::uint8_t extension[16];
    std::uint8_t connected_count;
    std::uint8_t reserved1[15];
};
static_assert(sizeof(RawPadSample) == 120);
static_assert(offsetof(RawPadSample, angular) == 0x28);
static_assert(offsetof(RawPadSample, fingers) == 0x3c);
struct TriggerPacket
{
    std::uint8_t mask = 2, padding[7]{};
    struct Command
    {
        std::uint32_t mode;
        std::uint8_t reserved[4], data[48];
    } side[2]{};
};
static_assert(sizeof(TriggerPacket) == 120);
static_assert(offsetof(RawPadSample, connected) == 0x4c);
static_assert(offsetof(RawPadSample, timestamp_us) == 0x50);
static_assert(offsetof(RawPadSample, connected_count) == 0x68);

constexpr int kAlreadyInitialized = static_cast<int>(0x80960003);
// The classic two-motor rumble (the other mode is the DualSense's haptics).
constexpr int kVibrationModeCompatible = 2;

struct PadVibration
{
    std::uint8_t large_motor;
    std::uint8_t small_motor;
};

struct PadColor
{
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::uint8_t reserved;
};

extern "C"
{
    int sceUserServiceInitialize(const void *params);
    int sceUserServiceTerminate(void);
    int sceUserServiceGetInitialUser(int *user);
    int sceUserServiceGetLoginUserIdList(int *users);
    int scePadSetMotionSensorState(int handle, bool enabled);
    int scePadSetTriggerEffect(int handle, const TriggerPacket *packet);
    int scePadInit(void);
    int scePadOpen(int user, int type, int index, const void *parameters);
    int scePadRead(int handle, RawPadSample *samples, int count);
    int scePadClose(int handle);
    int scePadSetVibrationMode(int handle, int mode);
    int scePadSetVibration(int handle, const PadVibration *vibration);
    int scePadSetLightBar(int handle, const PadColor *color);
}
} // namespace hui::ps5
