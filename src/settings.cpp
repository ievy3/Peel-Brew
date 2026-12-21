// SPDX-License-Identifier: MIT
#include "settings.h"
#include "storage/storage.h"
#include <cstdio>
#include <fstream>
#include <map>

const char* const LANGUAGE_CODES[4] = {"en", "ko", "zh-cn", "zh-hant"};

static std::map<std::string, std::string> pairs(const std::string& path) {
    std::map<std::string, std::string> out;
    std::ifstream in(path);
    std::string line;
    auto trim = [](std::string s) {
        const char* blank = " \t\r\"'";
        const auto a = s.find_first_not_of(blank);
        return a == std::string::npos ? std::string() : s.substr(a, s.find_last_not_of(blank) - a + 1);
    };
    while (out.size() < 500 && std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq != std::string::npos && line[0] != '#') out[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    return out;
}

static int code(const std::string& s) {
    for (int i = 0; i < 4; ++i) if (s == LANGUAGE_CODES[i]) return i;
    return -1;
}

int menuVolume(const std::string& systemConf, const std::string& peelConf) {
    if (pairs(systemConf)["sounds"] == "off") return 0;
    const auto v = pairs(peelConf)["peel_menu_volume"];       // Peel keeps steps of 5
    if (v.empty() || v.size() > 3 || v.find_first_not_of("0123456789") != std::string::npos) return 75;
    const int n = std::stoi(v);
    return n <= 100 && n % 5 == 0 ? n : 75;
}

Settings Settings::load(const std::string& path) {
    auto p = pairs(path);
    Settings s;
    s.language = code(p["language"]);
    s.card = p["card"] == "1" ? 1 : p["card"] == "2" ? 2 : 0;
    s.light = p["theme"] == "light";
    s.newest = p["sort"] == "newest";
    s.lookForList = p["updates"] != "off";
    s.toldApp = p["told"].substr(0, 24);
    s.cacheMb = p["cache"] == "4" ? 4 : p["cache"] == "16" ? 16 : 8;
    return s;
}

bool Settings::save(const std::string& path) const {
    char text[256];
    const int n = snprintf(text, sizeof text, "language = %s\ntheme = %s\ncard = %s\nsort = %s\ncache = %d\nupdates = %s\ntold = %s\n", language < 0 ? "system" : LANGUAGE_CODES[language],
        light ? "light" : "dark", card == 1 ? "1" : card == 2 ? "2" : "ask", newest ? "newest" : "name", cacheMb, lookForList ? "on" : "off", toldApp.c_str());
    return n > 0 && n < int(sizeof text) && replaceFile(path, text);
}

int Settings::effectiveLanguage(const std::string& systemConf) const {
    if (language >= 0) return language;
    const int system = code(pairs(systemConf)["language"]);
    return system < 0 ? 0 : system;
}
