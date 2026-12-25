// ps5-homebrew-ui - Controller tools for homebrew applications.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/components/tools.hpp"
#include "ui/components/overlay.hpp"
#include <algorithm>
#include <cmath>
namespace hui::ui
{
namespace
{
// Version 4-L uses one block of 80 data and 20 Reed-Solomon check bytes.
using Byte = std::uint8_t;
Byte product(Byte x, Byte y)
{
    int result = 0;
    for (int i = 7; i >= 0; --i)
    {
        result = (result << 1) ^ ((result >> 7) * 0x11d);
        if ((y >> i) & 1)
            result ^= x;
    }
    return static_cast<Byte>(result);
}
std::array<Byte, 100> codewords(std::string_view payload)
{
    std::array<Byte, 100> data{};
    int bit = 0;
    auto put = [&](int value, int length)
    {
        while (length--)
        {
            data[bit / 8] |= ((value >> length) & 1) << (7 - bit % 8);
            ++bit;
        }
    };
    put(4, 4);
    put(static_cast<int>(payload.size()), 8);
    for (unsigned char b : payload)
        put(b, 8);
    put(0, 4);
    const int padding = 80 - bit / 8;
    for (int i = 0; i < padding; ++i)
        put(i % 2 ? 0x11 : 0xec, 8);
    std::array<Byte, 21> generator{1};
    Byte root = 1;
    for (int i = 1; i <= 20; ++i)
    {
        for (int j = i; j > 0; --j)
            generator[j] ^= product(generator[j - 1], root);
        root = product(root, 2);
    }
    auto remainder = data;
    for (int i = 0; i < 80; ++i)
    {
        Byte factor = remainder[i];
        for (int j = 1; j <= 20; ++j)
            remainder[i + j] ^= product(generator[j], factor);
    }
    std::copy(remainder.begin() + 80, remainder.end(), data.begin() + 80);
    return data;
}
} // namespace
bool QRDisplay::encode(std::string_view payload)
{
    modules_.fill(false);
    payload_.clear();
    expanded_ = false;
    if (payload.empty() || payload.size() > 78)
        return false;
    payload_ = payload;
    const auto data = codewords(payload);
    std::array<bool, side * side> reserved{};
    auto put = [&](int x, int y, bool value)
    {
        if (x < 0 || x >= side || y < 0 || y >= side)
            return;
        reserved[y * side + x] = true;
        modules_[y * side + x] = value;
    };
    for (int i = 0; i < side; ++i)
    {
        put(6, i, i % 2 == 0);
        put(i, 6, i % 2 == 0);
    }
    auto finder = [&](int cx, int cy)
    {
        for (int y = -4; y <= 4; ++y)
            for (int x = -4; x <= 4; ++x)
            {
                int d = std::max(std::abs(x), std::abs(y));
                put(cx + x, cy + y, d != 2 && d != 4);
            }
    };
    finder(3, 3);
    finder(side - 4, 3);
    finder(3, side - 4);
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x)
            put(26 + x, 26 + y, std::max(std::abs(x), std::abs(y)) != 1);
    // Format for level L, mask zero. Write both copies around the finders.
    auto format = [](int i) { return ((0x77c4 >> i) & 1) != 0; };
    for (int i = 0; i < 6; ++i)
        put(8, i, format(i));
    put(8, 7, format(6));
    put(8, 8, format(7));
    put(7, 8, format(8));
    for (int i = 9; i < 15; ++i)
        put(14 - i, 8, format(i));
    for (int i = 0; i < 8; ++i)
        put(side - 1 - i, 8, format(i));
    for (int i = 8; i < 15; ++i)
        put(8, side - 15 + i, format(i));
    put(8, side - 8, true);
    int bit = 0;
    bool up = true;
    for (int col = side - 1; col > 0; col -= 2)
    {
        if (col == 6)
            --col;
        for (int j = 0; j < side; ++j)
        {
            int y = up ? side - 1 - j : j;
            for (int x = col; x >= col - 1; --x)
            {
                if (reserved[y * side + x])
                    continue;
                bool value = bit < 800 && ((data[bit / 8] >> (7 - bit % 8)) & 1);
                put(x, y, value != ((x + y) % 2 == 0));
                ++bit;
            }
        }
        up = !up;
    }
    return true;
}
bool QRDisplay::dark(int x, int y) const
{
    return x >= 0 && x < side && y >= 0 && y < side && modules_[y * side + x];
}
Event QRDisplay::handle(const InputFrame &i, Feedback &f)
{
    if (i.is_pressed(Action::back) && !expanded_)
    {
        play_cue(f, style, style.sounds.cancel);
        return Event::cancelled;
    }
    if ((i.is_pressed(Action::confirm) || i.is_pressed(Action::back)) && !payload_.empty())
    {
        expanded_ = !expanded_;
        play_cue(f, style, style.sounds.change);
        return Event::changed;
    }
    return Event::none;
}
void QRDisplay::draw(Canvas &c) const
{
    const auto &t = style.theme;
    Painter p(c.list, c.fonts, t, c.glass);
    p.panel(bounds_);
    auto b = bounds_.inset(20);
    float cell = std::floor(std::min(b.w, b.h - (expanded_ ? 0 : 68)) / (side + 8));
    if (payload_.empty() || cell < 1)
    {
        p.body(fit_body(p, "QR unavailable", 24, b.w), b.x, b.cy(), 24, t.text);
        return;
    }
    const float span = cell * (side + 8), x0 = std::floor(b.cx() - span / 2),
                y0 = std::floor(b.cy() - span / 2 - (expanded_ ? 0 : 34));
    // Scanner contrast and the four-module quiet zone are invariant across themes.
    c.list.rounded_rect({x0, y0, span, span}, 0, gfx::Color::rgb(0xffffff));
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side;)
        {
            if (!dark(x, y))
            {
                ++x;
                continue;
            }
            int start = x;
            while (dark(x, y))
                ++x;
            c.list.rounded_rect(
                {x0 + (start + 4) * cell, y0 + (y + 4) * cell, (x - start) * cell, cell}, 0,
                gfx::Color::rgb(0));
        }
    if (!expanded_)
        p.body(fit_body(p, payload_, 28, b.w), b.cx(), b.y + b.h - 14, 28, t.text,
               gfx::Align::center);
}
} // namespace hui::ui
