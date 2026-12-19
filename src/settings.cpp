// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings.h"
#include <fcntl.h>
#include <unistd.h>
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

Settings Settings::load(const std::string& path) {
    auto p = pairs(path);
    Settings s;
    s.language = code(p["language"]);
    s.card = p["card"] == "1" ? 1 : p["card"] == "2" ? 2 : 0;
    s.light = p["theme"] == "light";
    s.newest = p["sort"] == "newest";
    s.cacheMb = p["cache"] == "4" ? 4 : p["cache"] == "16" ? 16 : 8;
    return s;
}

bool Settings::save(const std::string& path) const {
    char text[160];
    const int n = snprintf(text, sizeof text, "language = %s\ntheme = %s\ncard = %s\nsort = %s\ncache = %d\n", language < 0 ? "system" : LANGUAGE_CODES[language],
        light ? "light" : "dark", card == 1 ? "1" : card == 2 ? "2" : "ask", newest ? "newest" : "name", cacheMb);
    const auto tmp = path + ".new";
    const int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW | O_CLOEXEC, 0644);
    if (fd < 0) return false;
    const bool ok = write(fd, text, size_t(n)) == n && !fsync(fd);
    close(fd);
    if (ok && !rename(tmp.c_str(), path.c_str())) return true;
    unlink(tmp.c_str());
    return false;
}

int Settings::effectiveLanguage(const std::string& systemConf) const {
    if (language >= 0) return language;
    const int system = code(pairs(systemConf)["language"]);
    return system < 0 ? 0 : system;
}
