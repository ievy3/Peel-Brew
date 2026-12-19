// SPDX-License-Identifier: GPL-3.0-or-later
#include "catalog.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
#include "../json.h"

bool safeId(const std::string& id) {
    return !id.empty() && id.size() <= 64 && id[0] != '-' &&
        std::all_of(id.begin(), id.end(), [](unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; });
}

bool safeFileName(const std::string& n) {
    if (n.size() < 6 || n.size() > 85 || n.compare(n.size() - 5, 5, ".3dsx") || n.find("..") != std::string::npos) return false;
    if (!isalnum((unsigned char)n[0])) return false;
    return std::all_of(n.begin(), n.end(), [](unsigned char c) { return c < 128 && (isalnum(c) || (c && strchr(" ._'()+-", c))); });
}

bool allowedUrl(const std::string& url, bool redirect) {
#ifdef PEEL_BREW_TEST
    if (!url.compare(0, 18, "https://localhost:")) return true;
#endif
    if (url.size() > 4096 || url.compare(0, 8, "https://")) return false;
    for (unsigned char c : url) if (c <= 0x20 || c >= 0x7f || c == '\\') return false;
    const auto host = url.substr(8, url.find_first_of("/?#", 8) - 8);   // a port or a user name makes the match fail
    if (host == "github.com") return true;
    return redirect && (host == "release-assets.githubusercontent.com" || host == "objects.githubusercontent.com");
}

static Grade grade(const std::string& s) {
    return s == "playable" ? Grade::Playable : s == "partial" ? Grade::Partial : s == "broken" ? Grade::Broken : Grade::Untested;
}

Catalog Catalog::load(const std::string& path) {
    static const char* codes[LANGUAGES] = {"en", "ko", "zh-cn", "zh-hant"};
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("catalogue missing");
    std::string text(std::istreambuf_iterator<char>(in), {});
    if (text.size() > 4 * 1024 * 1024) throw std::runtime_error("catalogue too large");
    const auto root = json::parse(text);
    if (root["schema"].integer() != 1) throw std::runtime_error("catalogue schema not supported");
    Catalog c;
    c.version = root["version"].str();
    c.content = root["content"].str();
    std::set<std::string> ids, files;
    for (const auto& g : root["games"].items) {
        Game o;
        o.id = g["id"].str(); o.title = g["title"].str(); o.developer = g["developer"].str();
        o.category = g["category"].str(); o.controls = g["controls"].str(); o.players = g["players"].str();
        o.version = g["version"].str(); o.released = g["released"].str(); o.sha256 = g["sha256"].str();
        o.url = g["url"].str(); o.file = g["file"].str(); o.page = g["page"].str();
        o.license = g["license"].str(); o.licenseUrl = g["license_url"].str(); o.size = g["size"].integer();
        const auto& t = g["compat"];
        o.grade = grade(t["grade"].str());
        o.testPeel = t["peel"].str(); o.testDevice = t["device"].str(); o.testOs = t["os"].str(); o.testDate = t["date"].str();
        for (int i = 0; i < LANGUAGES; ++i) {
            o.description[i] = g["description"][codes[i]].str(g["description"]["en"].str());
            o.issues[i] = t["issues"][codes[i]].str(t["issues"]["en"].str());
        }
        const auto& port = g["port"];
        o.port = port["is"].boolean;
        o.sound = g["sound"].boolean;
        o.original = port["original"].str(); o.dataFiles = port["files"].str(); o.dataFolder = port["folder"].str();
        for (int i = 0; i < LANGUAGES; ++i) o.setup[i] = port["setup"][codes[i]].str(port["setup"]["en"].str());
        const auto image = [&](const char* kind) {
            auto name = g["images"][kind].str();
            return name == o.id + "-" + kind + ".png" ? name : std::string();
        };
        auto lower = o.file;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return char(tolower(ch)); });
        const bool hash = o.sha256.size() == 64 && o.sha256.find_first_not_of("0123456789abcdef") == std::string::npos;
        if (!safeId(o.id) || !safeFileName(o.file) || !hash || !allowedUrl(o.url, false) || o.title.empty() ||
            (!o.original.empty() && (o.dataFiles.empty() || o.dataFolder.empty())) ||
            o.size <= 0 || o.size > MAX_FILE || g["format"].str() != "3dsx" || !ids.insert(o.id).second || !files.insert(lower).second)
            throw std::runtime_error("catalogue entry rejected: " + o.id);
        o.icon = image("icon"); o.screenshot = image("screenshot");
        c.games.push_back(std::move(o));
    }
    if (c.games.empty()) throw std::runtime_error("catalogue is empty");
    return c;
}

const Game* Catalog::find(const std::string& id) const {
    for (auto& g : games) if (g.id == id) return &g;
    return nullptr;
}
