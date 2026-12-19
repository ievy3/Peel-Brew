// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>

struct Settings {
    int language = -1;              // -1: as BananaOS; 0 en, 1 ko, 2 zh-cn, 3 zh-hant
    int card = 0;                   // 0: ask; 1 or 2
    bool light = false;             // light theme instead of the dark one
    bool newest = false;            // sort by date instead of name
    int cacheMb = 8;                // 4, 8 or 16

    static Settings load(const std::string& path);
    bool save(const std::string& path) const;
    int effectiveLanguage(const std::string& systemConf) const;
};
extern const char* const LANGUAGE_CODES[4];
