// SPDX-License-Identifier: MIT
#pragma once
#include <string>

struct Settings {
    int language = -1;              // -1: as BananaOS; 0 en, 1 ko, 2 zh-cn, 3 zh-hant
    int card = 0;                   // 0: ask; 1 or 2
    bool light = false;             // light theme instead of the dark one
    bool newest = false;            // sort by date instead of name
    int cacheMb = 8;                // 4, 8 or 16
    bool lookForList = true;        // look for a newer list of games when the store opens
    std::string toldApp;            // the newest app version the user was told about

    static Settings load(const std::string& path);
    bool save(const std::string& path) const;
    int effectiveLanguage(const std::string& systemConf) const;
};
extern const char* const LANGUAGE_CODES[4];

// The menu volume, 0 to 100: Peel 3DS's own setting, so that both menus sound alike; 0 when BananaOS turned sounds off.
int menuVolume(const std::string& systemConf, const std::string& peelConf);
