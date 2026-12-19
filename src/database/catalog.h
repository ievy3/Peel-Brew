// SPDX-License-Identifier: GPL-3.0-or-later
// The bundled, reviewed list of games.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

constexpr int LANGUAGES = 4;                            // en, ko, zh-cn, zh-hant
constexpr int64_t MAX_FILE = 128 * 1024 * 1024;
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

struct Catalog {
    std::string version, content;
    std::vector<Game> games;
    // Throws with a reason when the file is missing, damaged or holds an unsafe entry.
    static Catalog load(const std::string& path);
    const Game* find(const std::string& id) const;
};

bool safeFileName(const std::string& name);             // a plain .3dsx name that cannot leave its folder
bool safeId(const std::string& id);
bool allowedUrl(const std::string& url, bool redirect); // https on a reviewed host, without port or user
