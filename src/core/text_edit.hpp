// ps5-homebrew-ui - Grapheme boundaries shared by text entry components.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace hui::text_edit
{

std::uint32_t first_codepoint(std::string_view text);
// Byte count of the first extended grapheme. Zero only for empty input.
std::size_t first_grapheme_bytes(std::string_view text);
int length(std::string_view text);
void erase_first(std::string &text);
void erase_last(std::string &text);

// Measure with the caller's actual face and tracking. A clipped last line
// also needs a mark when the line itself fits but more lines follow.
template <typename Measure>
std::string fit(std::string_view text, float width, Measure measure, std::string_view mark = "...",
                bool more_lines = false)
{
    if (!more_lines && measure(text) <= width)
        return std::string(text);
    if (measure(mark) > width)
        return {};
    std::string candidate;
    std::size_t best = 0;
    for (std::size_t end = 0; end < text.size();)
    {
        end += first_grapheme_bytes(text.substr(end));
        if (text[end - 1] == ' ')
            continue;
        candidate.assign(text.substr(0, end));
        candidate.append(mark);
        if (measure(candidate) > width)
            break;
        best = end;
    }
    candidate.assign(text.substr(0, best));
    candidate.append(mark);
    return candidate;
}

// Drops single-line control characters and replaces malformed UTF-8.
std::string single_line(std::string_view text);
// Appends as many complete graphemes as fit, including when the insertion
// extends the last grapheme already in the field. Zero leaves the limit open.
bool append(std::string &text, std::string_view input, int limit);

} // namespace hui::text_edit
