// SPDX-License-Identifier: MIT
#include "update.h"
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <vector>
#include "../network/http.h"
#include "../sha256.h"
#include "../storage/storage.h"

std::string ListUpdate::address() {
#ifdef PEEL_BREW_TEST
    const char* a = getenv("PEEL_BREW_TEST_LIST");          // the tests never ask the real one
    return a ? a : "";
#else
    return LIST_ADDRESS;
#endif
}

ListUpdate::ListUpdate(std::string a, std::string b, std::string f, int64_t r, int w)
    : base(std::move(a)), bundled(std::move(b)), folder(std::move(f)), revision(r), wake(w) {
    worker = std::thread([this] {
        try { outcome = run(); }
        catch (const std::exception& e) { outcome = Outcome::Failed; detail = e.what(); }
        static const char* names[] = {"current", "updated", "pictures", "failed"};
        fprintf(stderr, "List: %s%s%s\n", names[int(outcome)], detail.empty() ? "" : ", ", detail.c_str());
        finished = true;
        const uint64_t one = 1;
        if (write(wake, &one, sizeof one) < 0) fprintf(stderr, "wake: %s\n", strerror(errno));
    });
}

ListUpdate::~ListUpdate() {
    stop = true;
    if (worker.joinable()) worker.join();
}

static std::string hashOf(const std::string& path) {
    Fd f(open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC));
    return f ? hashFile(f.get()) : "";
}

static bool makeFolder(const std::string& path) { return !mkdir(path.c_str(), 0755) || errno == EEXIST; }

ListUpdate::Outcome ListUpdate::run() {
    Http http;
    auto fetch = [&](const std::string& name, size_t limit, std::string& out) {
        out.clear();
        return http.get(base + name, 0, stop, [&](int64_t length, bool partial) { return !partial && length <= int64_t(limit); },
            [&](const char* data, size_t n) { if (out.size() + n > limit) return false; out.append(data, n); return true; });
    };
    std::string text, picture;
    const auto reply = fetch("catalog.json", MAX_LIST, text);
    if (reply.result == NetResult::Certificate) why = Failure::Certificate;
    if (reply.result != NetResult::Ok) { detail = reply.result == NetResult::Sink ? "unexpected length" : reply.detail; return Outcome::Failed; }
    Catalog list = Catalog::parse(text);
    if (list.revision < revision) return Outcome::Current;

    const std::string pictures = folder + "/images/";
    if (!makeFolder(folder) || !makeFolder(folder + "/images")) {
        detail = strerror(errno);
        if (list.revision == revision) return Outcome::Current;     // nothing to save but pictures
        why = Failure::CardWrite;
        return Outcome::Failed;
    }
    int got = 0, missing = 0;
    bool reachable = true;
    for (auto& [name, p] : list.pictures) {
        if (stop) return Outcome::Failed;
        if (hashOf(pictures + name) == p.sha256) continue;
        if (hashOf(bundled + name) == p.sha256) { unlink((pictures + name).c_str()); continue; }    // the app has the right one
        // A picture that does not arrive is not worth losing the list for: the next look tries again.
        ++missing;
        if (!reachable) continue;
        const auto r = fetch("images/" + name, size_t(p.size), picture);
        if (r.result == NetResult::Ok) {
            Sha256 sum;
            sum.add(picture.data(), picture.size());
            if (sum.hex() == p.sha256 && replaceFile(pictures + name, picture)) { --missing; ++got; }
        } else if (r.result != NetResult::Status && r.result != NetResult::Sink) reachable = false;
    }
    if (stop) return Outcome::Failed;
    if (missing) detail = std::to_string(missing) + " pictures missing";
    if (list.revision == revision) return got ? Outcome::Pictures : Outcome::Current;
    if (!replaceFile(folder + "/catalog.json", text)) { detail = "the list could not be saved"; why = Failure::CardWrite; return Outcome::Failed; }

    if (DIR* d = opendir(pictures.c_str())) {               // pictures of games that left the list
        std::vector<std::string> old;
        while (auto e = readdir(d)) if (e->d_name[0] != '.' && !list.pictures.count(e->d_name)) old.push_back(e->d_name);
        closedir(d);
        for (auto& n : old) unlink((pictures + n).c_str());
    }
    fresh = std::move(list);
    return Outcome::Updated;
}
