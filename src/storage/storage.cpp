// SPDX-License-Identifier: MIT
#include "storage.h"
#include <dirent.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <sys/sysmacros.h>
#include <unistd.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include "../json.h"
#include "../sha256.h"

static const char RECORDS[] = ".peel-brew.json", PART[] = ".peel-brew-", PART_END[] = ".part";
constexpr size_t MAX_LISTED = 2000;

Fd& Fd::operator=(Fd&& o) noexcept { std::swap(fd, o.fd); return *this; }
Fd::~Fd() { if (fd >= 0) close(fd); }

std::string partName(const std::string& id) { return PART + id + PART_END; }

std::string hashFile(int fd, const std::atomic<bool>* stop) {
    Sha256 h;
    std::vector<char> buf(128 * 1024);
    if (lseek(fd, 0, SEEK_SET) < 0) return {};
    for (;;) {
        if (stop && *stop) return {};
        ssize_t n = read(fd, buf.data(), buf.size());
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) return {};
        if (!n) return h.hex();
        h.add(buf.data(), size_t(n));
    }
}

static bool writeAll(int fd, const std::string& s) {
    for (size_t at = 0; at < s.size();) {
        ssize_t n = write(fd, s.data() + at, s.size() - at);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        at += size_t(n);
    }
    return true;
}

// The mount a path is on, from /proc/mounts.
bool replaceFile(const std::string& path, const std::string& text) {
    const auto tmp = path + ".new";
    unlink(tmp.c_str());
    {
        Fd fd(open(tmp.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644));
        if (!fd || !writeAll(fd.get(), text) || fsync(fd.get())) { unlink(tmp.c_str()); return false; }
    }
    if (!rename(tmp.c_str(), path.c_str())) return true;
    unlink(tmp.c_str());
    return false;
}

static std::string mountOf(const std::string& path) {
    std::ifstream in("/proc/mounts");
    std::string line, best;
    while (std::getline(in, line)) {
        std::istringstream f(line);
        std::string device, dir;
        f >> device >> dir;
        if ((path == dir || dir == "/" || !path.compare(0, dir.size() + 1, dir + "/")) && dir.size() >= best.size()) best = dir;
    }
    return best;
}

std::vector<Card> Storage::cards() const {
    std::vector<Card> out(2);
    out[0].number = 1;
    out[0].roms = root + "/data/roms";
    out[1].number = 2;
    std::string line;
    std::ifstream slot(root + "/run/banana/sd2/roms");
    if (std::getline(slot, line) && line.size() > 1 && line[0] == '/' && line.find("..") == std::string::npos) out[1].roms = root + line;
    for (auto& c : out) {
        struct stat st;
        struct statvfs v;
        if (c.roms.empty() || stat(c.roms.c_str(), &st) || !S_ISDIR(st.st_mode) || statvfs(c.roms.c_str(), &v)) continue;
        if (root.empty()) {
            // Without its card, /data is a RAM disk and /run/sd2 a plain folder.
            const auto mount = mountOf(c.roms);
            if (c.number == 1 ? mount != "/data" || !access("/run/banana/data-failed", F_OK)
                              : mount == "/" || mount == "/run" || mount == "/data") continue;
        }
        c.device = st.st_dev;
        std::ifstream("/sys/dev/block/" + std::to_string(major(st.st_dev)) + ":" + std::to_string(minor(st.st_dev)) + "/../diskseq") >> c.disk;
        c.free = int64_t(v.f_bavail) * int64_t(v.f_frsize);
        c.total = int64_t(v.f_blocks) * int64_t(v.f_frsize);
        c.present = true;
    }
    return out;
}

bool Storage::still(const Card& card) const {
    for (auto& c : cards()) if (c.number == card.number) return c.present && c.same(card);
    return false;
}

Fd Storage::folder(const Card& card, bool create, std::string& error) const {
    Fd at(open(card.roms.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    for (const char* name : {"", "3ds", "Homebrew"}) {
        if (*name) {
            if (create && mkdirat(at.get(), name, 0755) && errno != EEXIST) { error = strerror(errno); return {}; }
            at = Fd(openat(at.get(), name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
        }
        struct stat st;
        if (!at || fstat(at.get(), &st)) { error = strerror(errno); return {}; }
        if (st.st_dev != card.device) { error = "not on the card"; return {}; }
    }
    return at;
}

bool Storage::soundFile() const {
    const auto card = cards()[0];
    if (!card.present) return false;
    Fd at(open((root + "/data").c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    struct stat st;
    for (const char* name : {"peel", "save", "Azahar", "sdmc", "3ds"}) {
        if (!at || (mkdirat(at.get(), name, 0755) && errno != EEXIST)) return false;
        at = Fd(openat(at.get(), name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
        if (!at || fstat(at.get(), &st) || st.st_dev != card.device) return false;
    }
    Fd file(openat(at.get(), "dspfirm.cdc", O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644));
    if (!file) return errno == EEXIST;
    fsync(at.get());
    return true;
}

bool Storage::readRecords(int dir, std::vector<Record>& out, bool* damaged) {
    out.clear();
    if (damaged) *damaged = false;
    Fd fd(openat(dir, RECORDS, O_RDONLY | O_NOFOLLOW | O_CLOEXEC));
    if (!fd) return errno == ENOENT;
    struct stat st;
    if (fstat(fd.get(), &st) || !S_ISREG(st.st_mode) || st.st_size > 1024 * 1024) return false;
    std::string text(size_t(st.st_size), 0);
    if (read(fd.get(), &text[0], text.size()) != ssize_t(text.size())) return false;
    try {
        const auto root = json::parse(text);
        if (root["schema"].integer() != 1) return false;
        for (auto& f : root["files"].items) {
            Record r;
            r.id = f["id"].str(); r.title = f["title"].str(); r.version = f["version"].str(); r.file = f["file"].str();
            r.sha256 = f["sha256"].str(); r.installed = f["installed"].str();
            r.size = f["size"].integer(); r.mtime = f["mtime"].integer();
            r.previous = f["previous"].str();
            if (!r.previous.empty()) r.previousSize = f["previousSize"].integer();
            if (safeId(r.id) && safeFileName(r.file) && r.sha256.size() == 64 && r.size > 0) out.push_back(r);
        }
    } catch (const std::exception&) { out.clear(); if (damaged) *damaged = true; return false; }
    return true;
}

bool Storage::recoverRecords(int dir, std::vector<Record>& out) {
    bool damaged = false;
    if (readRecords(dir, out, &damaged)) return true;
    if (!damaged) return false;         // a read error or a newer format: leave it alone
    for (int i = 1; i < 10; ++i) {
        const auto aside = std::string(RECORDS) + ".bad" + std::to_string(i);
        if (!syscall(SYS_renameat2, dir, RECORDS, dir, aside.c_str(), 1 /* RENAME_NOREPLACE */)) {
            fprintf(stderr, "Damaged record file kept as %s\n", aside.c_str());
            return true;
        }
        if (errno != EEXIST) break;
    }
    return false;
}

bool Storage::writeRecords(int dir, const std::vector<Record>& records) {
    std::string s = "{\n  \"schema\": 1,\n  \"note\": \"Files installed by Peel Brew 3DS. Other files are never changed.\",\n  \"files\": [";
    for (size_t i = 0; i < records.size(); ++i) {
        auto& r = records[i];
        s += std::string(i ? "," : "") + "\n    {\"id\": " + json::quote(r.id) + ", \"title\": " + json::quote(r.title) +
            ", \"version\": " + json::quote(r.version) + ", \"file\": " + json::quote(r.file) +
            ", \"size\": " + std::to_string(r.size) + ", \"mtime\": " + std::to_string(r.mtime) +
            ", \"sha256\": " + json::quote(r.sha256) +
            (r.previous.empty() ? "" : ", \"previous\": " + json::quote(r.previous) + ", \"previousSize\": " + std::to_string(r.previousSize)) + ", \"installed\": " + json::quote(r.installed) + "}";
    }
    s += "\n  ]\n}\n";
    const std::string tmp = std::string(RECORDS) + ".new";
    unlinkat(dir, tmp.c_str(), 0);
    {
        Fd fd(openat(dir, tmp.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644));
        if (!fd || !writeAll(fd.get(), s) || fsync(fd.get())) { unlinkat(dir, tmp.c_str(), 0); return false; }
    }
    if (renameat(dir, tmp.c_str(), dir, RECORDS)) { unlinkat(dir, tmp.c_str(), 0); return false; }
    fsync(dir);
    return true;
}

static const Record* recordOf(const std::vector<Record>& all, const std::string& file) {
    for (auto& r : all) if (!strcasecmp(r.file.c_str(), file.c_str())) return &r;      // exFAT ignores case
    return nullptr;
}

bool Storage::replaceable(int dir, const std::string& file, bool& exists) {
    struct stat st;
    exists = !fstatat(dir, file.c_str(), &st, AT_SYMLINK_NOFOLLOW);
    if (!exists) return errno == ENOENT;
    std::vector<Record> records;
    if (!S_ISREG(st.st_mode) || !readRecords(dir, records)) return false;
    auto r = recordOf(records, file);
    if (!r || (r->size != st.st_size && r->previousSize != st.st_size)) return false;
    Fd fd(openat(dir, file.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC));
    const auto sum = fd ? hashFile(fd.get()) : std::string();
    return !sum.empty() && (sum == r->sha256 || sum == r->previous);
}

static std::unique_ptr<DIR, int (*)(DIR*)> list(int fd) {       // takes the descriptor over
    DIR* d = fd < 0 ? nullptr : fdopendir(fd);
    if (!d && fd >= 0) close(fd);
    return {d, closedir};
}

void Storage::cleanParts(int dir) {
    auto d = list(openat(dir, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    if (!d) return;
    const size_t head = strlen(PART), tail = strlen(PART_END);
    std::vector<std::string> old;
    while (auto e = readdir(d.get())) {
        const std::string n = e->d_name;
        if (n.size() > head + tail && !n.compare(0, head, PART) && !n.compare(n.size() - tail, tail, PART_END) &&
            safeId(n.substr(head, n.size() - head - tail))) old.push_back(n);
    }
    for (auto& n : old) unlinkat(dir, n.c_str(), 0);
}

Storage::Removal Storage::remove(const Card& card, const std::string& file) {
    std::string error;
    if (!safeFileName(file) || !still(card)) return Removal::Failed;
    Fd dir = folder(card, false, error);
    std::vector<Record> records;
    if (!dir || !readRecords(dir.get(), records)) return Removal::Failed;
    bool exists = false;
    const bool ours = replaceable(dir.get(), file, exists);
    if (exists && !ours) return Removal::NotOurs;
    if (exists && unlinkat(dir.get(), file.c_str(), 0)) return Removal::Failed;
    records.erase(std::remove_if(records.begin(), records.end(),
        [&](const Record& r) { return !strcasecmp(r.file.c_str(), file.c_str()); }), records.end());
    writeRecords(dir.get(), records);       // a record without its file is ignored, so a failure here is harmless
    return exists ? Removal::Done : Removal::Gone;
}

std::string Storage::hashOf(const std::string& path, int dir, const std::string& name, int64_t size, int64_t mtime) {
    auto it = hashes.find(path);
    if (it != hashes.end() && it->second.size == size && it->second.mtime == mtime) return it->second.sha256;
    Fd fd(openat(dir, name.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC));
    auto sum = fd ? hashFile(fd.get()) : std::string();
    if (!sum.empty()) hashes[path] = {size, mtime, sum};
    return sum;
}

std::vector<LocalFile> Storage::scan(const std::vector<Card>& cards, const Catalog& catalog) {
    std::vector<LocalFile> out;
    for (auto& card : cards) {
        if (!card.present) continue;
        std::vector<Record> records;
        std::string error;
        if (Fd dir = folder(card, false, error)) readRecords(dir.get(), records);
        std::function<void(int, const std::string&, int)> walk = [&](int parent, const std::string& rel, int depth) {
            auto d = list(parent);
            if (!d) return;
            const int here = dirfd(d.get());
            while (auto e = readdir(d.get())) {
                const std::string name = e->d_name;
                struct stat st;
                if (name[0] == '.' || out.size() >= MAX_LISTED || fstatat(here, name.c_str(), &st, AT_SYMLINK_NOFOLLOW) ||
                    st.st_dev != card.device) continue;
                if (S_ISDIR(st.st_mode)) {
                    if (depth < 7) walk(openat(here, name.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC), rel + name + "/", depth + 1);
                    continue;
                }
                if (!S_ISREG(st.st_mode) || name.size() < 6 || strcasecmp(name.c_str() + name.size() - 5, ".3dsx")) continue;
                LocalFile f;
                f.card = card.number;
                f.size = st.st_size;
                f.relative = rel + name;
                f.path = card.roms + "/3ds/" + f.relative;
                f.title = name.substr(0, name.size() - 5);
                if (const Record* r = rel == "Homebrew/" ? recordOf(records, name) : nullptr) {
                    f.id = r->id; f.title = r->title; f.version = r->version;
                    const bool same = r->size == st.st_size &&
                        (r->mtime == st.st_mtime || hashOf(f.path, here, name, st.st_size, st.st_mtime) == r->sha256);
                    const Game* g = catalog.find(r->id);
                    const bool older = !same && !r->previous.empty() && r->previousSize == st.st_size &&
                        hashOf(f.path, here, name, st.st_size, st.st_mtime) == r->previous;
                    if (older) f.version.clear();       // an update was cut off before it replaced the file
                    f.state = older ? FileState::Update : !same ? FileState::Changed : g && g->sha256 != r->sha256 ? FileState::Update : FileState::Installed;
                } else {
                    for (auto& g : catalog.games)       // a copy the user already had: only equal sizes are worth hashing
                        if (g.size == st.st_size && hashOf(f.path, here, name, st.st_size, st.st_mtime) == g.sha256) {
                            f.id = g.id; f.title = g.title; f.version = g.version;
                            break;
                        }
                }
                out.push_back(std::move(f));
            }
        };
        Fd roms(open(card.roms.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC));
        if (roms) walk(openat(roms.get(), "3ds", O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC), "", 0);
    }
    std::sort(out.begin(), out.end(), [](const LocalFile& a, const LocalFile& b) {
        const int n = strcasecmp(a.title.c_str(), b.title.c_str());
        return n ? n < 0 : a.path < b.path;
    });
    return out;
}

const LocalFile* Storage::locate(const std::vector<LocalFile>& files, const Game& game, int card) {
    const LocalFile* found = nullptr;
    for (auto& f : files) {
        if (f.id != game.id || (card && f.card != card)) continue;
        if (!found || (found->state == FileState::Yours && f.state != FileState::Yours)) found = &f;
    }
    return found;
}
