// ps5-homebrew-ui - DualSense profiles, pointer motion, scrolling and tactile feedback.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/ps5/pad.hpp"
#include "platform/ps5/pad_abi.hpp"
#include <gtest/gtest.h>
#include <algorithm>

namespace hui::ps5
{
namespace
{
std::array<int, 4> users{7, 9, 11, 13};
TriggerPacket last_trigger;
bool supported = true;
int attempts = 0;
bool sensing = false;
} // namespace
extern "C"
{
    int sceUserServiceInitialize(const void *)
    {
        return 0;
    }
    int sceUserServiceTerminate()
    {
        return 0;
    }
    int sceUserServiceGetInitialUser(int *u)
    {
        *u = 7;
        return 0;
    }
    int sceUserServiceGetLoginUserIdList(int *out)
    {
        std::copy(users.begin(), users.end(), out);
        return 0;
    }
    int scePadInit()
    {
        return 0;
    }
    int scePadOpen(int user, int, int, const void *)
    {
        return user + 100;
    }
    int scePadClose(int)
    {
        return 0;
    }
    int scePadSetVibrationMode(int, int)
    {
        return 0;
    }
    int scePadSetVibration(int, const PadVibration *)
    {
        return 0;
    }
    int scePadSetLightBar(int, const PadColor *)
    {
        return 0;
    }
    int scePadSetMotionSensorState(int, bool enabled)
    {
        sensing = enabled && supported;
        return supported ? 0 : -1;
    }
    int scePadSetTriggerEffect(int, const TriggerPacket *packet)
    {
        last_trigger = *packet;
        ++attempts;
        return supported ? 0 : -1;
    }
    int scePadRead(int handle, RawPadSample *out, int count)
    {
        if (count < 2)
            return -1;
        out[0] = {};
        out[0].timestamp_us = 10;
        out[0].connected = 1;
        out[0].buttons = handle == 107 ? pad_bits::kCross : pad_bits::kCircle;
        out[0].contacts = 1;
        out[0].fingers[0] = {1919, 1079, 3, {}};
        out[0].angular[1] = .25f;
        out[1] = out[0];
        out[1].timestamp_us = 5;
        out[1].buttons = 0;
        return 2;
    }
}
TEST(PadAdapter, OrdersSamplesAndReleasesEffects)
{
    supported = true;
    attempts = 0;
    Pad pad;
    ASSERT_TRUE(pad.open());
    PadSample data[2];
    ASSERT_EQ(pad.read(data), 2u);
    EXPECT_EQ(data[0].timestamp_us, 5u);
    EXPECT_FLOAT_EQ(data[1].yaw, .25f);
    EXPECT_TRUE(data[1].finger.down);
    EXPECT_FLOAT_EQ(data[1].finger.x, 1.f);
    pad.resistance(.5f);
    pad.resistance(.5f);
    EXPECT_EQ(attempts, 1);
    EXPECT_EQ(last_trigger.mask, 2);
    EXPECT_EQ(last_trigger.side[1].mode, 1u);
    EXPECT_EQ(last_trigger.side[1].data[1], 4);
    pad.close();
    EXPECT_FALSE(sensing);
    EXPECT_EQ(last_trigger.side[1].mode, 0u);
}
TEST(PadAdapter, UnsupportedEffectsLeaveStandardInputAvailable)
{
    supported = false;
    attempts = 0;
    Pad pad;
    ASSERT_TRUE(pad.open());
    pad.resistance(.5f);
    pad.resistance(.8f);
    EXPECT_EQ(attempts, 1);
    PadSample data[2];
    ASSERT_EQ(pad.read(data), 2u);
    EXPECT_FALSE(data[1].motion);
    EXPECT_EQ(data[1].buttons, pad_bits::kCross);
    pad.close();
    supported = true;
}
TEST(PadAdapter, GuestsKeepTheirSlotsAndInputsSeparate)
{
    users = {7, 9, 11, 13};
    Pad pad;
    ASSERT_TRUE(pad.open());
    std::array<Pad, 3> guests;
    pad.discover(guests);
    EXPECT_EQ(guests[0].user(), 9);
    users = {11, 7, -1, 13};
    pad.discover(guests);
    EXPECT_FALSE(guests[0].is_open());
    EXPECT_EQ(guests[1].user(), 11);
    EXPECT_EQ(guests[2].user(), 13);
    PadSample data[2];
    ASSERT_EQ(guests[1].read(data), 2u);
    EXPECT_EQ(data[1].buttons, pad_bits::kCircle);
    users = {7, 9, 11, 13};
}
} // namespace hui::ps5
