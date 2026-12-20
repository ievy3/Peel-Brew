// SPDX-License-Identifier: MIT
// The reviewed list of games: the one that came with the app, or a newer one from the project page.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

constexpr int LANGUAGES = 4;                            // en, ko, zh-cn, zh-hant
constexpr int64_t MAX_FILE = 128 * 1024 * 1024;
constexpr size_t MAX_LIST = 4 * 1024 * 1024, MAX_PICTURE = 1024 * 1024;
#define LIST_ADDRESS "https://raw.githubusercontent.com/ievy3/Peel-Brew-3DS/main/database/online/v1/"
enum class Grade { Playable, Partial, Broken, Untested };

struct Game {
    std::string id, title, developer, category, controls, players;
    std::string description[LANGUAGES];
    std::string version, released, sha256, url, file, page, license, licenseUrl;
    std::string icon, screenshot;                       // file names in database/images, may be empty
    int64_t size = 0;
    Grade grade = Grade::Untested;
    std::string testPeel, testDevice, testOs, testDate;
    std::string issues[LANGUAGES];
    // A port of a commercial game. "original" is empty when the download is complete by itself.
    bool port = false;
    std::string original, dataFiles, dataFolder;        // the game the player must own, its files, their folder on SD card 1
    std::string setup[LANGUAGES];                       // one more step, may be empty
    bool sound = false;                                 // asks for dspfirm.cdc; see Storage::soundFile
};

struct Picture { std::string sha256; int64_t size = 0; };

struct Catalog {
    std::string version, content;
    std::string app;                                    // the newest released version of the store, may be empty
    int64_t revision = 0;                               // grows with every published list
    std::map<std::string, Picture> pictures;            // by file name
    std::vector<Game> games;
    // Throws with a reason when the file is missing, damaged or holds an unsafe entry.
    static Catalog load(const std::string& path);
    static Catalog parse(const std::string& text);
    const Game* find(const std::string& id) const;
};

bool safeFileName(const std::string& name);             // a plain .3dsx name that cannot leave its folder
bool safeId(const std::string& id);
bool allowedUrl(const std::string& url, bool redirect); // https on a reviewed host, without port or user
bool listUrl(const std::string& url);                  // a file of the published list
bool newerVersion(const std::string& a, const std::string& b);      // is a newer than b? 1.0.0-dev comes before 1.0.0
