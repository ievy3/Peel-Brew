// SPDX-License-Identifier: MIT
#include "catalog.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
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

bool listUrl(const std::string& url) {
#ifdef PEEL_BREW_TEST
    if (!url.compare(0, 18, "https://localhost:")) return true;
#endif
    const std::string base = LIST_ADDRESS;
    if (url.compare(0, base.size(), base) || url.find("..") != std::string::npos) return false;
    return std::all_of(url.begin() + long(base.size()), url.end(), [](unsigned char c) { return c < 128 && (isalnum(c) || c == '-' || c == '.' || c == '/'); });
}

bool newerVersion(const std::string& a, const std::string& b) {
    int x[3] = {}, y[3] = {};
    if (sscanf(a.c_str(), "%6d.%6d.%6d", x, x + 1, x + 2) != 3 || sscanf(b.c_str(), "%6d.%6d.%6d", y, y + 1, y + 2) != 3) return false;
    for (int i = 0; i < 3; ++i) if (x[i] != y[i]) return x[i] > y[i];
    return a.find('-') == std::string::npos && b.find('-') != std::string::npos;
}

static bool isHash(const std::string& s) { return s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos; }

static Grade grade(const std::string& s) {
    return s == "playable" ? Grade::Playable : s == "partial" ? Grade::Partial : s == "broken" ? Grade::Broken : Grade::Untested;
}

Catalog Catalog::load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("catalogue missing");
    std::string text(std::istreambuf_iterator<char>(in), {});
    return parse(text);
}

Catalog Catalog::parse(const std::string& text) {
    static const char* codes[LANGUAGES] = {"en", "ko", "zh-cn", "zh-hant"};
    if (text.size() > MAX_LIST) throw std::runtime_error("catalogue too large");
    const auto root = json::parse(text);
    if (root["schema"].integer() != 1) throw std::runtime_error("catalogue schema not supported");
    Catalog c;
    c.version = root["version"].str();
    c.content = root["content"].str();
    c.revision = std::max<int64_t>(0, root["revision"].integer());
    c.app = root["app"].str();
    if (c.app.size() > 24 || c.app.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyz.-") != std::string::npos) c.app.clear();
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
        if (!safeId(o.id) || !safeFileName(o.file) || !isHash(o.sha256) || !allowedUrl(o.url, false) || o.title.empty() ||
            (!o.original.empty() && (o.dataFiles.empty() || o.dataFolder.empty())) ||
            o.size <= 0 || o.size > MAX_FILE || g["format"].str() != "3dsx" || !ids.insert(o.id).second || !files.insert(lower).second)
            throw std::runtime_error("catalogue entry rejected: " + o.id);
        o.icon = image("icon"); o.screenshot = image("screenshot");
        for (auto& name : {o.icon, o.screenshot}) {
            const auto& p = root["pictures"][name];
            const Picture picture{p["sha256"].str(), p["size"].integer()};
            if (!name.empty() && isHash(picture.sha256) && picture.size > 0 && picture.size <= int64_t(MAX_PICTURE)) c.pictures[name] = picture;
        }
        c.games.push_back(std::move(o));
    }
    if (c.games.empty()) throw std::runtime_error("catalogue is empty");
    return c;
}

const Game* Catalog::find(const std::string& id) const {
    for (auto& g : games) if (g.id == id) return &g;
    return nullptr;
}
