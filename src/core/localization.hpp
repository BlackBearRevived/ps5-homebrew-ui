// ps5-homebrew-ui - Localization and locale-aware formatting.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <string_view>

namespace hui::i18n
{
struct Language
{
    const char *tag;
    const char *name;
};
inline constexpr Language languages[] = {
    {"", "System"},          {"en", "English"}, {"es", "Español"},  {"fr", "Français"},
    {"pt-BR", "Português"},  {"ar", "العربية"}, {"ja", "日本語"},   {"zh-Hans", "简体中文"},
    {"zh-Hant", "繁體中文"}, {"ko", "한국어"},  {"en-XA", "Pseudo"}};
using Catalog = std::map<std::string, std::string, std::less<>>;
std::string_view ps5_language(int code);
class Locale
{
  public:
    void install(std::string_view tag, const Catalog &messages);
    void set_system(std::string_view tag);
    void select(std::string_view tag);
    const std::string &language() const
    {
        return selected_.empty() ? system_ : selected_;
    }
    std::string_view base() const;
    bool rtl() const;
    std::uint64_t revision() const
    {
        return revision_;
    }
    std::string translate(std::string_view key) const;
    std::string_view category(std::uint64_t count) const;
    std::string plural(std::string_view key, std::uint64_t count) const;
    std::string number(std::uint64_t value) const;
    std::string date(int year, int month, int day) const;
    std::string file_size(std::uint64_t bytes) const;

  private:
    std::string system_ = "en", selected_;
    std::uint64_t revision_ = 0;
    std::map<std::string, Catalog, std::less<>> catalogs_;
    const std::string *lookup(std::string_view tag, std::string_view key) const;
    std::string digits(std::string value) const;
};
Locale &current();
inline std::string tr(std::string_view key)
{
    return current().translate(key);
}
} // namespace hui::i18n
