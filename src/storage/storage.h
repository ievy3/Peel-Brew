// SPDX-License-Identifier: MIT
// Cards, installed files and the rules that keep the user's own files untouched.
//
// Every write happens through a descriptor of <card>/roms/3ds/Homebrew that was opened one folder at a time without
// following links. Files the store installed are recorded in .peel-brew.json next to them. Only a file that is
// recorded AND still has the recorded checksum is ever replaced or deleted.
#pragma once
#include <sys/types.h>
#include <atomic>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "../database/catalog.h"

constexpr int64_t SPARE_SPACE = 16 * 1024 * 1024;       // left free on the card after a download

struct Card {
    int number = 1;                 // SD card 1 or 2
    bool present = false;
    std::string roms;               // /data/roms or /run/sd2/roms
    dev_t device = 0;
    uint64_t disk = 0;              // the kernel counts every inserted disk, so a swapped card differs
    int64_t free = 0, total = 0;
    bool same(const Card& o) const { return present == o.present && device == o.device && disk == o.disk && roms == o.roms; }
};

// Installed: ours and current. Update: ours, the catalogue has another version. Changed: ours once, edited since.
// Yours: put there by the user.
enum class FileState { Installed, Update, Changed, Yours };

struct LocalFile {
    std::string id;                 // catalogue id, empty when unknown
    std::string title, version, path, relative;
    int card = 1;
    int64_t size = 0;
    FileState state = FileState::Yours;
};

struct Record {
    std::string id, title, version, file, sha256, installed;
    int64_t size = 0, mtime = 0;
    std::string previous;           // during an update: the file it replaces, so a power cut leaves either one known
    int64_t previousSize = 0;
};

class Fd {
    int fd = -1;
public:
    Fd() = default;
    explicit Fd(int f) : fd(f) {}
    Fd(Fd&& o) noexcept : fd(o.fd) { o.fd = -1; }
    Fd& operator=(Fd&& o) noexcept;
    ~Fd();
    int get() const { return fd; }
    explicit operator bool() const { return fd >= 0; }
};

class Storage {
    std::string root;               // "" on the device; a folder in tests
    struct Known { int64_t size, mtime; std::string sha256; };
    std::map<std::string, Known> hashes;
    std::string hashOf(const std::string& path, int dir, const std::string& name, int64_t size, int64_t mtime);
public:
    explicit Storage(std::string testRoot = {}) : root(std::move(testRoot)) {}
    std::vector<Card> cards() const;                    // always two: [0] is SD 1, [1] is SD 2
    // Still the same card as when it was listed? A card pulled out leaves an ordinary folder behind.
    bool still(const Card& card) const;
    // Opens (and creates) roms/3ds/Homebrew. An invalid Fd means error is set.
    Fd folder(const Card& card, bool create, std::string& error) const;
    std::vector<LocalFile> scan(const std::vector<Card>& cards, const Catalog& catalog);
    // Where the game is now, our own copy first; nullptr when it is nowhere.
    static const LocalFile* locate(const std::vector<LocalFile>& files, const Game& game, int card = 0);

    enum class Removal { Done, Gone, NotOurs, Failed };
    Removal remove(const Card& card, const std::string& file);

    static bool readRecords(int dir, std::vector<Record>& out, bool* damaged = nullptr);    // false: damaged or unreadable
    // Reads them, or puts a damaged record file aside and starts an empty one: files on the card then count as the user's.
    static bool recoverRecords(int dir, std::vector<Record>& out);
    static bool writeRecords(int dir, const std::vector<Record>& records);
    // May a download put its file there? Yes when the name is free or holds our own unchanged file.
    static bool replaceable(int dir, const std::string& file, bool& exists);
    // Many homebrew games stop, or stay silent, when Peel's SD folder has no 3ds/dspfirm.cdc. Peel emulates the sound
    // chip itself, so an empty file is enough. Creates it on card 1 when it is missing; never touches an existing one.
    bool soundFile() const;
    static void cleanParts(int dir);                    // leftovers of a stopped run
};

std::string hashFile(int fd, const std::atomic<bool>* stop = nullptr);     // empty on a read error or when stopped
std::string partName(const std::string& id);
// Writes a whole file of our own: after a power cut either the old or the new text is there.
bool replaceFile(const std::string& path, const std::string& text);
