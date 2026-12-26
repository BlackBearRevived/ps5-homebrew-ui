// ps5-homebrew-ui - Shareable theme packs and runtime gallery.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/theme_pack.hpp"
#include "core/save_file.hpp"
#define UTF8PROC_STATIC
#include "third_party/utf8proc/utf8proc.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>

namespace hui::ui
{
namespace
{
using gfx::Color;
constexpr std::size_t limit = 16384;
constexpr PaletteEntry palette[] = {
    {"primary", "Primary", &Theme::primary},
    {"onPrimary", "On primary", &Theme::on_primary},
    {"surface", "Surface", &Theme::surface},
    {"surfaceHigh", "Surface high", &Theme::surface_high},
    {"focus", "Focus", &Theme::focus},
    {"text", "Text", &Theme::text},
    {"textMuted", "Text muted", &Theme::text_muted},
    {"accent", "Accent", &Theme::accent},
    {"secondary", "Secondary", &Theme::secondary},
    {"onSecondary", "On secondary", &Theme::on_secondary},
    {"page", "Page", &Theme::page},
    {"pageText", "Page text", &Theme::page_text},
    {"pageTextMuted", "Page text muted", &Theme::page_text_muted},
    {"outline", "Outline", &Theme::outline},
    {"shadow", "Shadow", &Theme::shadow},
    {"light", "Light", &Theme::light},
    {"danger", "Danger", &Theme::danger},
    {"success", "Success", &Theme::success},
    {"warning", "Warning", &Theme::warning},
    {"actionText", "Action text", &Theme::action_text},
};
constexpr const char *backgrounds[] = {"inherit", "ocean", "gradient", "aurora", "grid", "stars",
                                       "waves",   "bokeh", "phosphor", "paper",  "dots", "vista"};
constexpr const char *fonts[] = {"regular", "semibold", "display", "mono",
                                 "pixel",   "hand",     "serif"};
struct Scalar
{
    const char *group;
    const char *key;
    float Theme::*member;
    float low, high;
};
constexpr Scalar numbers[] = {{"shape", "radius", &Theme::radius, 0, 100},
                              {"shape", "cardRadius", &Theme::radius_card, 0, 64},
                              {"shape", "focusWidth", &Theme::focus_width, 1, 12},
                              {"shape", "focusGap", &Theme::focus_gap, 0, 18},
                              {"typography", "tracking", &Theme::tracking, 0, 6},
                              {"typography", "scale", &Theme::text_scale, 0.8f, 1.25f},
                              {"motion", "spring", &Theme::omega, 4, 100},
                              {"motion", "damping", &Theme::damping, 0.35f, 1.5f}};
int hex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}
bool color(std::string_view s, Color &out)
{
    if ((s.size() != 7 && s.size() != 9) || s[0] != '#')
        return false;
    unsigned v = 0;
    for (char c : s.substr(1))
    {
        int h = hex(c);
        if (h < 0)
            return false;
        v = v * 16 + static_cast<unsigned>(h);
    }
    out = s.size() == 7 ? Color::rgb(v) : Color::rgb(v >> 8, static_cast<float>(v & 255) / 255);
    return true;
}
std::string quote(std::string_view s)
{
    std::string out = "\"";
    for (char c : s)
    {
        if (c == '"' || c == '\\')
            out += '\\';
        out += c;
    }
    return out + '"';
}
std::string decimal(float v)
{
    char out[40];
    // Keep simple settings such as damping 0.85 readable without losing precision.
    std::snprintf(out, sizeof(out), "%.6g", static_cast<double>(v));
    if (std::strtof(out, nullptr) != v)
        std::snprintf(out, sizeof(out), "%.9g", static_cast<double>(v));
    return out;
}
bool valid_id(std::string_view id)
{
    return !id.empty() && id.size() <= 40 && id.front() != '-' && id.find("--") == id.npos &&
           id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string_view::npos;
}
bool valid_name(std::string_view s)
{
    if (s.size() > 96 || s.find_first_not_of(' ') == s.npos)
        return false;
    while (!s.empty())
    {
        utf8proc_int32_t cp = 0;
        auto bytes = utf8proc_iterate(reinterpret_cast<const utf8proc_uint8_t *>(s.data()),
                                      static_cast<utf8proc_ssize_t>(s.size()), &cp);
        if (bytes < 1 || cp < 32 || (cp >= 127 && cp <= 159) || (cp >= 0x2028 && cp <= 0x202e) ||
            (cp >= 0x2066 && cp <= 0x2069))
            return false;
        s.remove_prefix(static_cast<std::size_t>(bytes));
    }
    return true;
}

// Only the two object levels of the pack format are accepted. No recursive
// traversal, includes or arbitrary arrays in downloaded data.
struct Value
{
    std::string text;
    bool quoted = false;
};
struct Reader
{
    std::string_view s;
    std::map<std::string, Value> fields;
    void spaces()
    {
        while (!s.empty() && std::string_view(" \t\r\n").find(s.front()) != s.npos)
            s.remove_prefix(1);
    }
    bool take(char c)
    {
        spaces();
        if (s.empty() || s.front() != c)
            return false;
        s.remove_prefix(1);
        return true;
    }
    int unit()
    {
        if (s.size() < 4)
            return -1;
        int v = 0;
        for (char c : s.substr(0, 4))
        {
            int h = hex(c);
            if (h < 0)
                return -1;
            v = v * 16 + h;
        }
        s.remove_prefix(4);
        return v;
    }
    bool string(std::string &out)
    {
        if (!take('"'))
            return false;
        while (!s.empty() && out.size() <= 128)
        {
            char c = s.front();
            s.remove_prefix(1);
            if (c == '"')
                return true;
            if (static_cast<unsigned char>(c) < 32)
                return false;
            if (c != '\\')
            {
                out += c;
                continue;
            }
            if (s.empty())
                return false;
            c = s.front();
            s.remove_prefix(1);
            if (c == '"' || c == '/' || c == '\\')
            {
                out += c;
                continue;
            }
            if (c != 'u')
                return false;
            int cp = unit();
            if (cp < 32)
                return false;
            if (cp >= 0xd800 && cp <= 0xdbff)
            {
                if (!s.starts_with("\\u"))
                    return false;
                s.remove_prefix(2);
                int low = unit();
                if (low < 0xdc00 || low > 0xdfff)
                    return false;
                cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
            }
            else if (cp >= 0xdc00 && cp <= 0xdfff)
                return false;
            utf8proc_uint8_t bytes[4];
            auto n = utf8proc_encode_char(cp, bytes);
            out.append(reinterpret_cast<const char *>(bytes), static_cast<std::size_t>(n));
        }
        return false;
    }
    bool object(const std::string &prefix)
    {
        if (!take('{'))
            return false;
        std::set<std::string> seen;
        if (take('}'))
            return true;
        do
        {
            std::string key;
            if (!string(key) || key.empty() || key.find('.') != key.npos ||
                !seen.insert(key).second || !take(':'))
                return false;
            spaces();
            if (prefix.empty() &&
                (key == "colors" || key == "typography" || key == "motion" || key == "shape"))
            {
                if (!object(key + "."))
                    return false;
                continue;
            }
            if (s.empty() || fields.size() >= 64)
                return false;
            auto &value = fields[prefix + key];
            if (s.front() == '"')
            {
                value.quoted = true;
                if (!string(value.text))
                    return false;
            }
            else
            {
                auto n = s.find_first_of(",} \r\n\t");
                if (n == 0 || n > 32)
                    return false;
                value.text = s.substr(0, n);
                s.remove_prefix(n);
            }
        } while (take(','));
        return take('}');
    }
};
bool number(const std::string &value, float &out)
{
    // Tokenize before conversion so locale extensions, NaN and hex are rejected.
    std::string_view v = value;
    auto digit = [](char c) { return c >= '0' && c <= '9'; };
    auto digits = [&]
    {
        if (v.empty() || !digit(v.front()))
            return false;
        while (!v.empty() && digit(v.front()))
            v.remove_prefix(1);
        return true;
    };
    if (v.starts_with('-'))
        v.remove_prefix(1);
    if (v.starts_with('0'))
        v.remove_prefix(1);
    else if (!digits())
        return false;
    if (v.starts_with('.'))
    {
        v.remove_prefix(1);
        if (!digits())
            return false;
    }
    if (v.starts_with('E') || v.starts_with('e'))
    {
        v.remove_prefix(1);
        if (v.starts_with('+') || v.starts_with('-'))
            v.remove_prefix(1);
        if (!digits())
            return false;
    }
    if (!v.empty())
        return false;
    char *end = nullptr;
    out = std::strtof(value.c_str(), &end);
    return end == value.c_str() + value.size() && std::isfinite(out);
}
bool apply(ThemePack &p, const std::string &path, const Value &v)
{
    auto &t = p.tokens;
    if (path == "typography.caps" && !v.quoted && (v.text == "true" || v.text == "false"))
    {
        t.caps = v.text == "true";
        return true;
    }
    if (!v.quoted)
    {
        for (auto field : numbers)
            if (path == std::string(field.group) + "." + field.key)
            {
                float &x = t.*field.member;
                return number(v.text, x) && x >= field.low && x <= field.high;
            }
        return false;
    }
    for (auto field : palette)
        if (path == "colors." + std::string(field.key))
            return color(v.text, t.*field.member);
    if (path == "typography.heading" || path == "typography.label")
    {
        for (std::size_t i = 0; i < std::size(fonts); ++i)
            if (v.text == fonts[i])
            {
                (path == "typography.label" ? t.label : t.heading) = static_cast<FontRole>(i);
                return true;
            }
    }
    if (path == "soundSet")
    {
        if (v.text == "paper")
            t.sounds = audio::SoundSet::paper;
        else if (v.text == "glass" || v.text == "water")
            t.sounds = audio::SoundSet::glass;
        else
            return false;
        return true;
    }
    if (path == "backdrop")
        return set_backdrop(p, v.text);
    return false;
}
} // namespace

std::span<const PaletteEntry> theme_palette()
{
    return palette;
}
std::span<const char *const> backdrop_names()
{
    return backgrounds;
}
std::span<const char *const> font_names()
{
    return fonts;
}
std::string color_hex(Color c)
{
    char s[10];
    auto byte = [](float v)
    { return static_cast<unsigned>(std::round(std::clamp(v, 0.f, 1.f) * 255)); };
    std::snprintf(s, sizeof(s), "#%02X%02X%02X%02X", byte(c.r), byte(c.g), byte(c.b), byte(c.a));
    if (byte(c.a) == 255)
        s[7] = 0;
    return s;
}
std::string theme_id(std::string_view name)
{
    std::string id;
    for (char c : name)
    {
        if (id.size() >= 40)
            break;
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            id += c;
        else if (!id.empty() && id.back() != '-')
            id += '-';
    }
    if (!id.empty() && id.back() == '-')
        id.pop_back();
    if (id.empty())
        id = "pack-" + std::to_string(save::crc32(name));
    if (find_theme(id))
        id += "-copy";
    return id;
}
Theme ThemePack::view() const
{
    auto t = tokens;
    t.id = id.c_str();
    t.name = name.c_str();
    t.family = "CUSTOM THEME";
    t.summary = "Theme Lab   /   Custom pack";
    return t;
}
bool set_backdrop(ThemePack &pack, std::string_view name)
{
    auto it = std::ranges::find(backgrounds, name);
    if (it == std::end(backgrounds) || !pack.tokens.id)
        return false;
    const auto *base = find_theme(pack.tokens.id);
    if (!base)
        return false;
    auto &b = pack.tokens.backdrop;
    b = base->backdrop;
    if (name == "ocean")
    {
        b = {gfx::BackdropMode::waves,
             {Color::rgb(0x031526), Color::rgb(0x103c56), Color::rgb(0x176485),
              Color::rgb(0x63e6d4)}};
    }
    else if (name != "inherit")
    {
        b.mode = static_cast<gfx::BackdropMode>(it - std::begin(backgrounds) - 1);
        b.params[0] = .5f;
        b.params[1] = .3f;
        b.params[2] = .5f;
        b.params[3] = 0;
    }
    pack.backdrop = name;
    return true;
}
std::string parse_theme_pack(std::string_view json, ThemePack &destination)
{
    if (json.size() > limit)
        return "Pack exceeds 16 KiB";
    Reader r{json, {}};
    if (!r.object(""))
        return "Invalid theme JSON";
    r.spaces();
    if (!r.s.empty())
        return "Unexpected trailing data";
    auto &f = r.fields;
    if (!f["name"].quoted || !valid_name(f["name"].text))
        return "Invalid theme name";
    ThemePack p;
    p.name = f["name"].text;
    if (f.contains("id") && !f["id"].quoted)
        return "Invalid theme ID";
    p.id = f.contains("id") ? f["id"].text : theme_id(p.name);
    if (!valid_id(p.id) || find_theme(p.id))
        return "Invalid or reserved theme ID";
    if (f.contains("extends") && !f["extends"].quoted)
        return "Invalid base";
    auto *base = find_theme(f.contains("extends") ? f["extends"].text : "acrylic");
    if (!base)
        return "Unknown base theme";
    p.tokens = *base;
    for (auto &[path, v] : f)
    {
        if (path == "name" || path == "id" || path == "extends")
            continue;
        if (!apply(p, path, v))
            return "Invalid theme field: " + path;
    }
    destination = std::move(p);
    return {};
}
std::string read_theme_pack(const std::string &path, ThemePack &destination)
{
    std::string contents;
    if (!save::read_file(path, &contents, limit))
        return "Cannot read pack (16 KiB maximum)";
    return parse_theme_pack(contents, destination);
}

std::string theme_json(const ThemePack &p)
{
    const auto &t = p.tokens;
    const auto *base = t.id ? find_theme(t.id) : nullptr;
    if (!base || !valid_name(p.name) || !valid_id(p.id) || find_theme(p.id) ||
        static_cast<unsigned>(t.heading) >= std::size(fonts) ||
        static_cast<unsigned>(t.label) >= std::size(fonts) || t.sounds >= audio::SoundSet::count ||
        std::ranges::find(backgrounds, p.backdrop) == std::end(backgrounds))
        return {};
    std::string out = "{\n  \"name\": " + quote(p.name) + ",\n  \"id\": " + quote(p.id) +
                      ",\n  \"extends\": " + quote(base->id);
    auto group = [&](const char *key, const std::string &values)
    {
        if (!values.empty())
            out += ",\n  " + quote(key) + ": {\n    " + values + "\n  }";
    };
    std::string values;
    auto field = [&](const char *name, const std::string &value)
    {
        if (!values.empty())
            values += ",\n    ";
        values += quote(name) + ": " + value;
    };
    for (auto f : palette)
    {
        auto a = t.*f.member, b = base->*f.member;
        if (a.r != b.r || a.g != b.g || a.b != b.b || a.a != b.a)
            field(f.key, quote(color_hex(a)));
    }
    group("colors", values);
    for (std::string_view name : {"shape", "typography", "motion"})
    {
        values.clear();
        for (auto f : numbers)
            if (f.group == name && t.*f.member != base->*f.member)
                field(f.key, decimal(t.*f.member));
        if (name == "typography")
        {
            field("heading", quote(fonts[static_cast<unsigned>(t.heading)]));
            field("label", quote(fonts[static_cast<unsigned>(t.label)]));
            field("caps", t.caps ? "true" : "false");
        }
        group(name.data(), values);
    }
    return out + ",\n  \"backdrop\": " + quote(p.backdrop) +
           ",\n  \"soundSet\": " + quote(audio::sound_set_name(t.sounds)) + "\n}\n";
}

std::string theme_cpp(const ThemePack &pack)
{
    // Normalize to the exact same byte colours and inheritance as a JSON import.
    ThemePack p;
    if (!parse_theme_pack(theme_json(pack), p).empty())
        return {};
    const auto &t = p.tokens;
    const auto &base = *find_theme(t.id);
    std::string name = p.id;
    std::replace(name.begin(), name.end(), '-', '_');
    std::string out =
        "#pragma once\n#include \"ui/theme.hpp\"\n\ninline hui::ui::Theme hui_theme_" + name +
        "()\n{\n    auto t = *hui::ui::find_theme(" + quote(base.id) + ");\n";
    auto line = [&](std::string key, std::string value)
    { out += "    t." + key + " = " + value + ";\n"; };
    auto cpp_float = [](float v)
    {
        auto n = decimal(v);
        if (n.find_first_of(".eE") == n.npos)
            n += ".0";
        return n + "f";
    };
    auto literal = [&](Color c)
    {
        return "hui::gfx::Color{" + cpp_float(c.r) + ", " + cpp_float(c.g) + ", " + cpp_float(c.b) +
               ", " + cpp_float(c.a) + "}";
    };
    line("id", quote(p.id));
    line("name", quote(p.name));
    line("family", quote(p.view().family));
    line("summary", quote(p.view().summary));
    for (auto f : palette)
    {
        std::string key;
        for (char c : std::string_view(f.key))
        {
            if (c >= 'A' && c <= 'Z')
            {
                key += '_';
                c = static_cast<char>(c - 'A' + 'a');
            }
            key += c;
        }
        line(key, literal(t.*f.member));
    }
    line("radius", cpp_float(t.radius));
    line("radius_card", cpp_float(t.radius_card));
    line("focus_width", cpp_float(t.focus_width));
    line("focus_gap", cpp_float(t.focus_gap));
    line("text_scale", cpp_float(t.text_scale));
    line("tracking", cpp_float(t.tracking));
    line("omega", cpp_float(t.omega));
    line("damping", cpp_float(t.damping));
    line("heading", std::string("hui::ui::FontRole::") + fonts[static_cast<unsigned>(t.heading)]);
    line("label", std::string("hui::ui::FontRole::") + fonts[static_cast<unsigned>(t.label)]);
    line("caps", t.caps ? "true" : "false");
    line("sounds", std::string("hui::audio::SoundSet::") + audio::sound_set_name(t.sounds));
    if (p.backdrop != "inherit")
    {
        line("backdrop.mode",
             "hui::gfx::BackdropMode::" + (p.backdrop == "ocean" ? "waves" : p.backdrop));
        for (int i = 0; i < 4; ++i)
        {
            line("backdrop.colors[" + std::to_string(i) + "]", literal(t.backdrop.colors[i]));
            line("backdrop.params[" + std::to_string(i) + "]", cpp_float(t.backdrop.params[i]));
        }
    }
    return out + "    return t;\n}\n";
}
ThemeLibrary::ThemeLibrary() : gallery_(themes().begin(), themes().end())
{
    gallery_.reserve(gallery_.size() + slots_.size());
}
const Theme *ThemeLibrary::find(std::string_view id) const
{
    for (auto &t : gallery_)
        if (t.id == id)
            return &t;
    return nullptr;
}
ThemePack ThemeLibrary::edit(std::size_t i) const
{
    if (i >= gallery_.size())
        return {};
    const auto &t = gallery_[i];
    if (i < themes().size())
    {
        std::string name = std::string(t.name) + " custom";
        return {theme_id(name), name, t};
    }
    const auto &slot = slots_[i - themes().size()];
    ThemePack p{t.id, t.name, t, slot.backdrop};
    const auto &base = *find_theme(slot.base);
    p.tokens.id = base.id;
    p.tokens.name = base.name;
    p.tokens.family = base.family;
    p.tokens.summary = base.summary;
    return p;
}
std::string ThemeLibrary::install(const ThemePack &p, bool persist)
{
    auto *existing = find(p.id);
    const std::size_t i =
        existing ? static_cast<std::size_t>(existing - gallery_.data()) : gallery_.size();
    if (i < themes().size())
        return "Reserved theme";
    if (i >= themes().size() + slots_.size())
        return "Gallery full (16 packs)";
    if (persist)
    {
        if (directory_.empty() || !save::ensure_directory(directory_))
            return "Cannot open themes folder";
        const auto path = directory_ + "/" + p.id;
        if (auto err = save::write_atomic(path + ".hpp", theme_cpp(p)); !err.empty())
            return "Header: " + err;
        if (auto err = save::write_atomic(path + ".json", theme_json(p)); !err.empty())
            return "JSON: " + err;
    }
    // Keep the addresses of metadata stable even for existing widget copies.
    auto &slot = slots_[i - themes().size()];
    std::memcpy(slot.id, p.id.c_str(), p.id.size() + 1);
    std::memcpy(slot.name, p.name.c_str(), p.name.size() + 1);
    slot.base = p.tokens.id;
    slot.backdrop = p.backdrop;
    auto t = p.view();
    t.id = slot.id;
    t.name = slot.name;
    if (i == gallery_.size())
        gallery_.push_back(t);
    else
        gallery_[i] = t;
    return {};
}
std::string ThemeLibrary::save(const ThemePack &pack)
{
    ThemePack checked;
    if (auto e = parse_theme_pack(theme_json(pack), checked); !e.empty())
        return e;
    return install(checked, true);
}
std::vector<std::string> ThemeLibrary::load(const std::string &directory)
{
    directory_ = directory;
    std::vector<std::string> errors;
    auto files = save::list_files(directory);
    std::sort(files.begin(), files.end());
    for (const auto &file : files)
    {
        if (!file.ends_with(".json") ||
            !valid_id(std::string_view(file).substr(0, file.size() - 5)))
            continue;
        ThemePack p;
        auto err = read_theme_pack(directory + "/" + file, p);
        if (err.empty() && p.id + ".json" != file)
            err = "Filename must match pack ID";
        if (err.empty())
            err = install(p, false);
        if (!err.empty())
            errors.push_back(file + ": " + err);
    }
    return errors;
}
} // namespace hui::ui
