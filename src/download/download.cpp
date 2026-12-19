// SPDX-License-Identifier: GPL-3.0-or-later
#include "download.h"
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include "../network/http.h"
#include "../sha256.h"

#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE 1
#endif
constexpr int ATTEMPTS = 3;

const char* failureName(Failure f) {
    static const char* names[] = {"ok", "cancelled", "offline", "timeout", "certificate", "server", "address",
                                  "space", "card-gone", "card-write", "name-taken", "damaged"};
    return names[int(f)];
}

Download::Download(const Storage& s, const Game& g, const Card& c, int w) : storage(s), game(g), card(c), wake(w) {
    worker = std::thread([this] {
        try { failure = run(); }
        catch (const std::exception& e) { failure = Failure::CardWrite; detail = e.what(); }
        fprintf(stderr, "Download %s: %s, %lld bytes, attempt %d%s%s\n", game.id.c_str(), failureName(failure),
                (long long)got, int(tries), detail.empty() ? "" : ", ", detail.c_str());
        finished = true;
        const uint64_t one = 1;
        if (write(wake, &one, sizeof one) < 0) fprintf(stderr, "wake: %s\n", strerror(errno));
    });
}

Download::~Download() {
    stop = true;
    if (worker.joinable()) worker.join();
}

Failure Download::fetch(int file) {
    Http http;
    Sha256 sum;
    Failure local = Failure::None;
    int64_t checked = 0;
    auto restart = [&] {
        got = 0; checked = 0; sum = Sha256();
        return !ftruncate(file, 0) && !lseek(file, 0, SEEK_SET);
    };
    auto begin = [&](int64_t length, bool partial) {
        if (got && !partial && !restart()) { local = Failure::CardWrite; return false; }    // the server starts over
        if (length >= 0 && length + got != game.size) { local = Failure::Damaged; detail = "unexpected length"; return false; }
        return true;
    };
    auto sink = [&](const char* data, size_t n) {
        if (got + int64_t(n) > game.size) { local = Failure::Damaged; detail = "longer than announced"; return false; }
        for (size_t at = 0; at < n;) {
            const ssize_t w = write(file, data + at, n - at);
            if (w < 0 && errno == EINTR) continue;
            if (w <= 0) {
                const int e = errno;
                detail = strerror(e);
                local = e == ENOSPC ? Failure::Space : storage.still(card) ? Failure::CardWrite : Failure::CardGone;
                return false;
            }
            at += size_t(w);
        }
        sum.add(data, n);
        got += int64_t(n);
        if (got - checked >= 1024 * 1024) {     // writes can keep succeeding for a while after a card is pulled
            checked = got;
            if (!storage.still(card)) { local = Failure::CardGone; return false; }
        }
        return true;
    };
    for (int i = 1;; ++i) {
        tries = i;
        const auto reply = http.get(game.url, got, stop, begin, sink);
        if (local != Failure::None) return local;
        detail = reply.detail;
        switch (reply.result) {
        case NetResult::Cancelled: return Failure::Cancelled;
        case NetResult::Refused: return Failure::Address;
        case NetResult::Certificate: return Failure::Certificate;
        default: break;
        }
        if (reply.result == NetResult::Ok && got == game.size) break;
        const bool status = reply.result == NetResult::Status;
        if (status && reply.status == 416 && !restart()) return Failure::CardWrite;
        const bool temporary = !status || reply.status >= 500 || reply.status == 416 || reply.status == 429 || reply.status == 408;
        if (i == ATTEMPTS || !temporary)
            return status ? Failure::Server : reply.result == NetResult::Timeout ? Failure::Timeout : Failure::Offline;
        for (int ms = 0; ms < 1500 * i && !stop; ms += 50) std::this_thread::sleep_for(std::chrono::milliseconds(50));
        if (stop) return Failure::Cancelled;
    }
    detail.clear();
    checking = true;
    if (sum.hex() != game.sha256) { detail = "checksum differs"; return Failure::Damaged; }
    if (fsync(file)) { detail = strerror(errno); return storage.still(card) ? Failure::CardWrite : Failure::CardGone; }
    // Read it back: what is on the card has to be right, not only what came over the network.
    posix_fadvise(file, 0, 0, POSIX_FADV_DONTNEED);
    char magic[4] = "";
    const auto onCard = hashFile(file, &stop);
    if (stop) return Failure::Cancelled;
    if (onCard != game.sha256) { detail = "read back differs"; return Failure::Damaged; }
    if (pread(file, magic, 4, 0) != 4 || memcmp(magic, "3DSX", 4)) { detail = "not a .3dsx"; return Failure::Damaged; }
    return Failure::None;
}

Failure Download::run() {
    if (!storage.still(card)) return Failure::CardGone;
    Fd dir = storage.folder(card, true, detail);
    if (!dir) return storage.still(card) ? Failure::CardWrite : Failure::CardGone;
    struct statvfs v;
    if (fstatvfs(dir.get(), &v)) return Failure::CardWrite;
    if (int64_t(v.f_bavail) * int64_t(v.f_frsize) < game.size + SPARE_SPACE) return Failure::Space;
    bool exists = false;
    std::vector<Record> records;        // before the transfer: a problem with them should not cost a whole download
    if (!Storage::recoverRecords(dir.get(), records)) { detail = "install records unreadable"; return Failure::CardWrite; }
    if (!Storage::replaceable(dir.get(), game.file, exists)) return Failure::NameTaken;

    // The hidden file goes away on every path out of here; after the rename there is nothing left to remove.
    struct Part {
        int dir;
        std::string name;
        ~Part() { unlinkat(dir, name.c_str(), 0); }
    } part{dir.get(), partName(game.id)};
    unlinkat(dir.get(), part.name.c_str(), 0);
    struct stat st {};
    {
        Fd file(openat(dir.get(), part.name.c_str(), O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644));
        if (!file) { const int e = errno; detail = strerror(e); return e == ENOSPC ? Failure::Space : Failure::CardWrite; }
        const Failure f = fetch(file.get());
        if (f != Failure::None) return f;
        if (fstat(file.get(), &st)) return Failure::CardWrite;
    }
    if (stop) return Failure::Cancelled;
    if (!storage.still(card)) return Failure::CardGone;
    // Look again: the name may have been taken while we were downloading.
    if (!Storage::replaceable(dir.get(), game.file, exists)) return Failure::NameTaken;
    if (!Storage::readRecords(dir.get(), records)) return Failure::CardWrite;

    // The record goes first and, for an update, names the old file too. Wherever the power goes off, the file that is
    // there is a known one. A record without its file is ignored.
    const auto before = records;
    char day[16] = "";
    const time_t now = time(nullptr);
    tm local {};
    localtime_r(&now, &local);
    strftime(day, sizeof day, "%Y-%m-%d", &local);
    Record mine{game.id, game.title, game.version, game.file, game.sha256, day, game.size, int64_t(st.st_mtime), "", 0};
    if (exists) for (auto& r : records) if (!strcasecmp(r.file.c_str(), game.file.c_str())) { mine.previous = r.sha256; mine.previousSize = r.size; }
    records.erase(std::remove_if(records.begin(), records.end(),
        [&](const Record& r) { return !strcasecmp(r.file.c_str(), game.file.c_str()); }), records.end());
    records.push_back(mine);
    if (!Storage::writeRecords(dir.get(), records)) { detail = "the install record could not be written"; return Failure::CardWrite; }
    const long moved = exists ? renameat(dir.get(), part.name.c_str(), dir.get(), game.file.c_str())
        : syscall(SYS_renameat2, dir.get(), part.name.c_str(), dir.get(), game.file.c_str(), RENAME_NOREPLACE);
    if (moved) {
        const int e = errno;
        detail = strerror(e);
        Storage::writeRecords(dir.get(), before);
        return e == EEXIST ? Failure::NameTaken : Failure::CardWrite;
    }
    fsync(dir.get());
    if (exists) {
        records.back().previous.clear();
        records.back().previousSize = 0;
        Storage::writeRecords(dir.get(), records);      // only tidying: the longer record is right as well
    }
    if (game.sound && !storage.soundFile()) fprintf(stderr, "dspfirm.cdc could not be created\n");
    return Failure::None;
}
