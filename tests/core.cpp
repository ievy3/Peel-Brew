// SPDX-License-Identifier: MIT
// Storage and download checks against a fake card tree and the local server in tests/server.py. No real card is used.
#include <fcntl.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <sys/stat.h>
#include <unistd.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include "database/catalog.h"
#include "database/update.h"
#include "download/download.h"
#include "json.h"
#include "settings.h"
#include "sha256.h"
#include "storage/storage.h"

namespace fs = std::filesystem;
static int bad = 0, good = 0;
#define CHECK(x) do { if (x) ++good; else { ++bad; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static std::string sha(const std::string& s) { Sha256 h; h.add(s.data(), s.size()); return h.hex(); }
static std::string slurp(const fs::path& p) { std::ifstream in(p, std::ios::binary); return {std::istreambuf_iterator<char>(in), {}}; }
static void spit(const fs::path& p, const std::string& s) { fs::create_directories(p.parent_path()); std::ofstream(p, std::ios::binary) << s; }
static bool throws(const std::function<void()>& f) { try { f(); } catch (const std::exception&) { return true; } return false; }

// The same bytes tests/server.py serves.
static std::string payload(size_t n) {
    std::string s(n, 0);
    for (size_t i = 0; i < n; ++i) s[i] = char(i * 31 + i / 251);
    s.replace(0, 4, "3DSX");
    return s;
}

static Failure fetch(const Storage& st, const Game& g, const Card& c, const std::function<void(Download&)>& during = {}) {
    int wake = eventfd(0, EFD_CLOEXEC);
    Failure f;
    {
        Download d(st, g, c, wake);
        if (during) during(d);
        pollfd p{wake, POLLIN, 0};
        CHECK(poll(&p, 1, 60000) == 1);
        CHECK(d.done());
        f = d.result();
    }
    close(wake);
    return f;
}

static size_t leftovers(const fs::path& dir) {
    size_t n = 0;
    if (fs::exists(dir)) for (auto& e : fs::directory_iterator(dir)) n += e.path().extension() == ".part" || e.path().extension() == ".new";
    return n;
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const fs::path work = argv[1];
    const std::string server = argv[2];         // https://localhost:port

    // Building blocks
    CHECK(sha("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(sha("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(sha(std::string(1000000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    for (size_t n : {55, 56, 63, 64, 65, 119, 120}) {
        const auto s = payload(n);
        Sha256 pieces;
        for (char c : s) pieces.add(&c, 1);
        CHECK(pieces.hex() == sha(s));
    }
    CHECK(json::parse("{\"a\":[1,\"\\ud55c\\uae00\",true,null]}")["a"].items[1].text == "한글");
    for (const char* s : {"", "{", "[1,]", "{\"a\":1}x", "\"\\ud800\"", "01x", "{\"a\" 1}", "\"a\nb\""}) CHECK(throws([&] { json::parse(s); }));
    CHECK(throws([] { json::parse(std::string(200, '[')); }));
    for (const char* s : {"StackMill.3dsx", "2048 3DS Port.3dsx"}) CHECK(safeFileName(s));
    for (const char* s : {"../a.3dsx", "a/b.3dsx", ".a.3dsx", "a..3dsx", "a\\b.3dsx", "a.3DSX", "a.sh", "a:b.3dsx", "", "a\n.3dsx", "é.3dsx"}) CHECK(!safeFileName(s));
    CHECK(allowedUrl("https://github.com/a/b/releases/download/1/a.3dsx", false));
    CHECK(allowedUrl("https://release-assets.githubusercontent.com/x?y=1", true));
    for (const char* s : {"http://github.com/a", "https://github.com.evil.example/a", "https://github.com:8443/a", "https://user@github.com/a",
                          "https://github.com\\@evil.example/a", "https://evil.example/github.com", "file:///etc/passwd", "https://github.com/a b"}) {
        CHECK(!allowedUrl(s, false));
        CHECK(!allowedUrl(s, true));
    }
    CHECK(!allowedUrl("https://release-assets.githubusercontent.com/x", false));

    // Fake cards
    const fs::path root = work / "root", card1 = root / "data/roms", card2 = root / "run/sd2/roms", home = card1 / "3ds/Homebrew";
    fs::create_directories(card1);
    Storage st(root.string());
    auto cards = st.cards();
    CHECK(cards[0].present && !cards[1].present);
    fs::create_directories(card2);
    spit(root / "run/banana/sd2/roms", "/run/sd2/roms\n");
    cards = st.cards();
    CHECK(cards[1].present && cards[1].free > 0);
    spit(root / "run/banana/sd2/roms", "/run/sd2/../../etc\n");
    CHECK(!st.cards()[1].present);
    spit(root / "run/banana/sd2/roms", "/run/sd2/roms\n");

    const auto body = payload(3000000);
    Game g;
    g.id = "demo"; g.title = "Demo"; g.version = "1.0"; g.file = "Demo.3dsx";
    g.size = int64_t(body.size()); g.sha256 = sha(body); g.url = server + "/ok";
    Catalog cat;
    cat.games = {g};
    auto with = [&](const std::string& path) { Game x = g; x.url = server + path; return x; };

    // A download, its record, and the copy on the other card
    if (argc > 3 && std::string(argv[3]) == "untrusted") {          // run without the test certificate
        CHECK(fetch(st, g, cards[0]) == Failure::Certificate);
        CHECK(!fs::exists(home / "Demo.3dsx") && leftovers(home) == 0);
        const int w = eventfd(0, EFD_CLOEXEC);
        ListUpdate u(server + "/list/", "", (work / "list").string(), 0, w);
        pollfd p{w, POLLIN, 0};
        CHECK(poll(&p, 1, 60000) == 1 && u.result() == ListUpdate::Outcome::Failed && u.reason() == Failure::Certificate);
        printf("untrusted certificate: %d passed, %d failed\n", good, bad);
        return bad != 0;
    }
    CHECK(fetch(st, g, cards[0]) == Failure::None);
    CHECK(slurp(home / "Demo.3dsx") == body);
    CHECK(leftovers(home) == 0);
    auto files = st.scan(cards, cat);
    CHECK(files.size() == 1 && files[0].state == FileState::Installed && files[0].id == "demo" && files[0].version == "1.0");
    CHECK(Storage::locate(files, g, 2) == nullptr && Storage::locate(files, g) == &files[0]);
    CHECK(fetch(st, with("/redirect"), cards[1]) == Failure::None);
    CHECK(slurp(card2 / "3ds/Homebrew/Demo.3dsx") == body);

    // An update replaces our own unchanged file
    {
        const auto next = payload(2000000);
        Game u = g;
        u.version = "2.0"; u.size = int64_t(next.size()); u.sha256 = sha(next); u.url = server + "/v2";
        Catalog c2;
        c2.games = {u};
        files = st.scan({cards[0]}, c2);
        CHECK(files.size() == 1 && files[0].state == FileState::Update);
        CHECK(fetch(st, u, cards[0]) == Failure::None);
        CHECK(slurp(home / "Demo.3dsx") == next);
        files = st.scan({cards[0]}, c2);
        CHECK(files.size() == 1 && files[0].state == FileState::Installed && files[0].version == "2.0");
        // A failed update leaves the working version alone
        Game broken = g;
        broken.url = server + "/corrupt";
        CHECK(fetch(st, broken, cards[0]) == Failure::Damaged);
        CHECK(slurp(home / "Demo.3dsx") == next);
    }

    // A file the user edited is neither replaced nor deleted, even with the same size and time
    {
        auto edited = slurp(home / "Demo.3dsx");
        const auto when = fs::last_write_time(home / "Demo.3dsx");
        edited[500] = char(edited[500] ^ 1);
        spit(home / "Demo.3dsx", edited);
        fs::last_write_time(home / "Demo.3dsx", when);
        CHECK(fetch(st, g, cards[0]) == Failure::NameTaken);
        CHECK(st.remove(cards[0], "Demo.3dsx") == Storage::Removal::NotOurs);
        CHECK(slurp(home / "Demo.3dsx") == edited);
        fs::last_write_time(home / "Demo.3dsx", when + std::chrono::hours(1));
        files = st.scan({cards[0]}, cat);
        CHECK(files.size() == 1 && files[0].state == FileState::Changed);
        fs::remove(home / "Demo.3dsx");
    }

    // The user's own files
    spit(home / "Demo.3dsx", "mine");
    CHECK(st.remove(cards[0], "Demo.3dsx") == Storage::Removal::NotOurs);
    fs::remove(home / ".peel-brew.json");
    CHECK(fetch(st, g, cards[0]) == Failure::NameTaken);
    CHECK(slurp(home / "Demo.3dsx") == "mine");
    CHECK(st.remove(cards[0], "Demo.3dsx") == Storage::Removal::NotOurs);
    fs::remove(home / "Demo.3dsx");
    spit(card1 / "3ds/Mine/copy.3DSX", body);
    files = st.scan({cards[0]}, cat);
    CHECK(files.size() == 1 && files[0].state == FileState::Yours && files[0].id == "demo");
    fs::remove_all(card1 / "3ds/Mine");

    // A damaged record file: refuse, do not guess
    spit(home / ".peel-brew.json", "{\"schema\":1,\"files\":[");
    spit(home / "Old.3dsx", "mine");
    CHECK(fetch(st, g, cards[0]) == Failure::None);         // it works again, and the damaged file is kept aside
    CHECK(slurp(home / ".peel-brew.json.bad1") == "{\"schema\":1,\"files\":[");
    CHECK(slurp(home / "Old.3dsx") == "mine" && st.remove(cards[0], "Old.3dsx") == Storage::Removal::NotOurs);
    CHECK(st.remove(cards[0], "Demo.3dsx") == Storage::Removal::Done);
    fs::remove(home / "Old.3dsx"); fs::remove(home / ".peel-brew.json.bad1");
    spit(home / ".peel-brew.json", "{\"schema\":2,\"files\":[]}");      // a newer format is not ours to touch
    CHECK(fetch(st, g, cards[0]) == Failure::CardWrite);
    CHECK(slurp(home / ".peel-brew.json") == "{\"schema\":2,\"files\":[]}");
    {   // An update cut off by a power loss: the old and the new file are both still ours
        std::string e;
        fs::remove(home / ".peel-brew.json");
        CHECK(fetch(st, g, cards[0]) == Failure::None);
        Fd d = st.folder(cards[0], false, e);
        std::vector<Record> r;
        CHECK(Storage::readRecords(d.get(), r) && r.size() == 1);
        r[0].previous = r[0].sha256; r[0].previousSize = r[0].size;
        r[0].sha256 = std::string(64, 'a'); r[0].size = 12345; r[0].mtime = 1;
        CHECK(Storage::writeRecords(d.get(), r));
        bool there = false;
        CHECK(Storage::replaceable(d.get(), "Demo.3dsx", there) && there);
        auto left = st.scan({cards[0]}, cat);
        CHECK(left.size() == 1 && left[0].state == FileState::Update);
        CHECK(fetch(st, g, cards[0]) == Failure::None);
        CHECK(Storage::readRecords(d.get(), r) && r.size() == 1 && r[0].previous.empty() && r[0].sha256 == g.sha256);
        CHECK(st.remove(cards[0], "Demo.3dsx") == Storage::Removal::Done);
    }
    spit(home / ".peel-brew.json", "{\"schema\":1,\"files\":[{\"id\":\"x\",\"file\":\"../../evil.3dsx\",\"sha256\":\"" + std::string(64, 'a') + "\",\"size\":1}]}");
    {
        std::string e;
        Fd d = st.folder(cards[0], false, e);
        std::vector<Record> r;
        CHECK(Storage::readRecords(d.get(), r) && r.empty());
    }
    CHECK(st.remove(cards[0], "../../evil.3dsx") == Storage::Removal::Failed);
    fs::remove(home / ".peel-brew.json");

    // Links never lead out of the folder
    const fs::path outside = work / "outside";
    fs::create_directories(outside);
    fs::remove_all(home);
    fs::create_directory_symlink(outside, home);
    CHECK(fetch(st, g, cards[0]) == Failure::CardWrite);
    CHECK(fs::is_empty(outside));
    fs::remove(home);
    fs::create_directories(home);
    spit(outside / "victim", "keep");
    fs::create_symlink(outside / "victim", home / "Demo.3dsx");
    CHECK(fetch(st, g, cards[0]) == Failure::NameTaken);
    fs::remove(home / "Demo.3dsx");
    fs::create_symlink(outside / "victim", home / partName("demo"));
    CHECK(fetch(st, g, cards[0]) == Failure::None);
    CHECK(slurp(outside / "victim") == "keep");
    CHECK(st.remove(cards[0], "Demo.3dsx") == Storage::Removal::Done);
    CHECK(st.remove(cards[0], "Demo.3dsx") == Storage::Removal::Gone);

    // Bad answers: nothing may be installed and nothing may be left behind
    const std::pair<const char*, Failure> cases[] = {
        {"/corrupt", Failure::Damaged}, {"/long", Failure::Damaged}, {"/short-length", Failure::Damaged}, {"/endless", Failure::Damaged},
        {"/404", Failure::Server}, {"/503", Failure::Server}, {"/evil-redirect", Failure::Address}, {"/http-redirect", Failure::Address},
        {"/loop", Failure::Address}, {"/cut-always", Failure::Offline}};
    for (auto& [path, want] : cases) {
        const auto f = fetch(st, with(path), cards[0]);
        if (f != want) printf("  %s gave %s\n", path, failureName(f));
        CHECK(f == want);
        CHECK(!fs::exists(home / "Demo.3dsx"));
        CHECK(leftovers(home) == 0);
    }
    {
        const std::string html = "<html>not a game</html>";
        Game x = with("/html");
        x.size = int64_t(html.size()); x.sha256 = sha(html);
        CHECK(fetch(st, x, cards[0]) == Failure::Damaged);
    }

    // Recovery: a connection cut halfway continues, with and without range support
    for (const char* path : {"/cut-once", "/cut-once-norange", "/503-once"}) {
        CHECK(fetch(st, with(path), cards[0]) == Failure::None);
        CHECK(slurp(home / "Demo.3dsx") == body);
        CHECK(st.remove(cards[0], "Demo.3dsx") == Storage::Removal::Done);
    }

    // Cancelling, before and during the body
    {
        Game loud = g;
        loud.sound = true; loud.id = "loud"; loud.file = "Loud.3dsx";
        const auto wanted = root.string() + "/data/peel/save/Azahar/sdmc/3ds/dspfirm.cdc";
        CHECK(access(wanted.c_str(), F_OK));                // games that do not ask leave Peel's folder alone
        CHECK(fetch(st, loud, cards[0]) == Failure::None);
        struct stat made {};
        CHECK(!stat(wanted.c_str(), &made) && made.st_size == 0);
        std::ofstream(wanted) << "the user's own";
        CHECK(st.soundFile());
        std::string kept;
        std::getline(std::ifstream(wanted), kept);
        CHECK(kept == "the user's own");
    }
    CHECK(fetch(st, with("/slow"), cards[0], [](Download& d) { while (!d.bytes()) usleep(1000); d.cancel(); }) == Failure::Cancelled);
    CHECK(fetch(st, with("/hang"), cards[0], [](Download& d) { usleep(200000); d.cancel(); }) == Failure::Cancelled);
    CHECK(fetch(st, with("/cut-always"), cards[0], [](Download& d) { while (d.attempt() < 2) usleep(1000); d.cancel(); }) == Failure::Cancelled);
    CHECK(leftovers(home) == 0 && !fs::exists(home / "Demo.3dsx"));

    // The card goes away halfway (its folder is swapped for another, as after an unmount)
    CHECK(fetch(st, with("/slow"), cards[1], [&](Download& d) {
        while (d.bytes() < 100000) usleep(1000);
        fs::remove(root / "run/banana/sd2/roms");
    }) == Failure::CardGone);
    CHECK(leftovers(card2 / "3ds/Homebrew") == 0);
    CHECK(slurp(card2 / "3ds/Homebrew/Demo.3dsx") == body);       // the copy installed earlier is intact
    CHECK(fetch(st, g, cards[1]) == Failure::CardGone);

    // The name is taken while downloading
    CHECK(fetch(st, with("/slow"), cards[0], [&](Download& d) {
        while (!d.bytes()) usleep(1000);
        spit(home / "Demo.3dsx", "mine");
    }) == Failure::NameTaken);
    CHECK(slurp(home / "Demo.3dsx") == "mine");
    fs::remove(home / "Demo.3dsx");

    // Too little room
    {
        Game x = g;
        x.size = cards[0].free + (1 << 30);      // other programs may free some meanwhile
        CHECK(fetch(st, x, cards[0]) == Failure::Space);
    }

    // Leftovers of a stopped run; look-alikes stay
    spit(home / partName("demo"), "x");
    spit(home / ".peel-brew-Not Ours.part", "x");
    spit(home / "other.part", "x");
    {
        std::string e;
        Fd d = st.folder(cards[0], false, e);
        Storage::cleanParts(d.get());
    }
    CHECK(!fs::exists(home / partName("demo")) && fs::exists(home / ".peel-brew-Not Ours.part") && fs::exists(home / "other.part"));

    // Settings: an old file without a theme stays dark, and the choice is kept
    {
        const auto file = (work / "settings.conf").string();
        spit(file, "language = ko\ncard = 2\nsort = newest\ncache = 4\n");
        auto s = Settings::load(file);
        CHECK(!s.light && s.language == 1 && s.card == 2 && s.newest && s.cacheMb == 4);
        CHECK(s.lookForList && s.toldApp.empty());
        s.light = true; s.lookForList = false; s.toldApp = "0.2.0";
        CHECK(s.save(file));
        s = Settings::load(file);
        CHECK(!s.lookForList && s.toldApp == "0.2.0");
        CHECK(s.light && s.language == 1 && s.card == 2 && s.newest && s.cacheMb == 4);
    }

    // Menu sounds follow Peel 3DS's volume, and BananaOS can turn them off
    {
        const auto banana = (work / "banana.conf").string(), peel = (work / "peel.conf").string();
        spit(banana, "language = ko\n");
        CHECK(menuVolume(banana, (work / "none.conf").string()) == 75);
        spit(peel, "peel_menu_volume = \"40\"\n");
        CHECK(menuVolume(banana, peel) == 40);
        for (const char* odd : {"peel_menu_volume = 42\n", "peel_menu_volume = 105\n", "peel_menu_volume = -5\n", "peel_menu_volume = loud\n"}) {
            spit(peel, odd);
            CHECK(menuVolume(banana, peel) == 75);
        }
        spit(peel, "peel_menu_volume = 0\n");
        CHECK(menuVolume(banana, peel) == 0);
        spit(peel, "peel_menu_volume = 100\n");
        spit(banana, "sounds = off\n");
        CHECK(menuVolume(banana, peel) == 0);
    }

    // Versions and the addresses of the published list
    CHECK(newerVersion("0.2.0", "0.1.0-dev") && newerVersion("0.1.0", "0.1.0-dev") && newerVersion("0.10.0", "0.9.9"));
    CHECK(!newerVersion("0.1.0-dev", "0.1.0-dev") && !newerVersion("0.1.0-dev", "0.1.0") && !newerVersion("", "0.1.0") && !newerVersion("x", "0.1.0"));
    CHECK(listUrl(LIST_ADDRESS "catalog.json") && listUrl(LIST_ADDRESS "images/a-b-icon.png"));
    for (const char* s : {LIST_ADDRESS "../x", LIST_ADDRESS "a?b", "https://raw.githubusercontent.com/someone/else/main/catalog.json", "http://localhost/x"}) CHECK(!listUrl(s));
    CHECK(!allowedUrl(LIST_ADDRESS "a.3dsx", false) && !allowedUrl(LIST_ADDRESS "a.3dsx", true));       // games never come from there

    // A newer list from the project page
    if (const char* dir = getenv("PEEL_BREW_TEST_LISTS")) {
        const fs::path online = dir, app = work / "app-images", own = work / "list";
        fs::create_directories(app);
        const std::string icon = "icon bytes", shot = "screenshot bytes";
        auto list = [&](int64_t revision, const std::string& iconSum) {
            return "{\"schema\":1,\"version\":\"v\",\"content\":\"c\",\"revision\":" + std::to_string(revision) + ",\"app\":\"9.0.0\",\"pictures\":{"
                "\"demo-icon.png\":{\"size\":" + std::to_string(icon.size()) + ",\"sha256\":\"" + iconSum + "\"},"
                "\"demo-screenshot.png\":{\"size\":" + std::to_string(shot.size()) + ",\"sha256\":\"" + sha(shot) + "\"},"
                "\"../evil.png\":{\"size\":1,\"sha256\":\"" + sha("x") + "\"}},\"games\":[{\"id\":\"demo\",\"title\":\"Demo\",\"file\":\"Demo.3dsx\","
                "\"format\":\"3dsx\",\"size\":5,\"sha256\":\"" + sha("x") + "\",\"url\":\"https://github.com/a/b/releases/download/1/a.3dsx\","
                "\"images\":{\"icon\":\"demo-icon.png\",\"screenshot\":\"demo-screenshot.png\"}}]}";
        };
        using O = ListUpdate::Outcome;
        Catalog fresh;
        Failure why = Failure::None;
        auto look = [&](int64_t revision, const std::string& where = "/list/", bool cancel = false) {
            const int wakeFd = eventfd(0, EFD_CLOEXEC);
            O o;
            {
                ListUpdate u(server + where, app.string() + "/", own.string(), revision, wakeFd);
                if (cancel) { usleep(100000); }
                else {
                    pollfd p{wakeFd, POLLIN, 0};
                    CHECK(poll(&p, 1, 60000) == 1 && u.done());
                }
                o = cancel ? O::Failed : u.result();
                if (!cancel) why = u.reason();
                if (o == O::Updated) fresh = std::move(u.fresh);
            }
            close(wakeFd);
            return o;
        };
        const auto file = own / "catalog.json", pictures = own / "images";
        CHECK(look(1) == O::Failed && !fs::exists(file));                               // not there
        for (const std::string& text : {std::string("<html>"), list(5, sha(icon)).substr(0, 300), std::string("{\"schema\":2}"), std::string(MAX_LIST + 1, ' ')}) {
            spit(online / "catalog.json", text);
            CHECK(look(1) == O::Failed && !fs::exists(file));
        }
        for (const char* p : {"/evil-redirect#", "/503#", "/cut-always#"}) CHECK(look(1, p) == O::Failed && !fs::exists(file));
        const auto began = std::chrono::steady_clock::now();
        look(1, "/hang#", true);
        CHECK(std::chrono::steady_clock::now() - began < std::chrono::seconds(4) && !fs::exists(file));

        spit(online / "catalog.json", list(5, sha(icon)));
        spit(online / "images/demo-icon.png", "other bytes");           // not what the list says
        spit(app / "demo-screenshot.png", shot);                        // came with the app
        spit(pictures / "gone-icon.png", "x");
        CHECK(look(6) == O::Current && !fs::exists(file));              // older than ours
        CHECK(look(1) == O::Updated);
        CHECK(fresh.revision == 5 && fresh.app == "9.0.0" && fresh.games.size() == 1 && fresh.pictures.size() == 2);
        CHECK(Catalog::load(file.string()).revision == 5);
        CHECK(!fs::exists(pictures / "demo-icon.png") && !fs::exists(pictures / "demo-screenshot.png") && !fs::exists(pictures / "gone-icon.png"));
        CHECK(look(5) == O::Current);
        spit(online / "images/demo-icon.png", icon);                    // the missing picture arrives later
        CHECK(look(5) == O::Pictures && slurp(pictures / "demo-icon.png") == icon);
        CHECK(look(5) == O::Current);
        spit(pictures / "demo-icon.png", "damaged");                    // repaired
        CHECK(look(5) == O::Pictures && slurp(pictures / "demo-icon.png") == icon);
        CHECK(!fs::exists(own / "evil.png") && !fs::exists(work / "evil.png"));
        spit(online / "catalog.json", list(7, sha("other")));           // a bad list later leaves the good one
        spit(online / "images/demo-icon.png", "other");
        fs::permissions(own, fs::perms::owner_all);
        fs::remove(file);
        fs::create_directories(file);                                   // it cannot be saved
        CHECK(look(5) == O::Failed && why == Failure::CardWrite && leftovers(own) == 0);
        fs::remove_all(own);
        spit(own, "no folder here");
        CHECK(look(7) == O::Current && look(5) == O::Failed && why == Failure::CardWrite);
        fs::remove(own);
    }

    // The shipped catalogue, and damaged ones
    if (argc > 3) {
        const auto c = Catalog::load(argv[3]);
        printf("catalogue: %zu games, version %s\n", c.games.size(), c.version.c_str());
        auto text = slurp(argv[3]);
        auto swap = [&](const std::string& a, const std::string& b) {
            auto t = text;
            const auto at = t.find(a);
            CHECK(at != std::string::npos);
            if (at != std::string::npos) t.replace(at, a.size(), b);
            spit(work / "bad.json", t);
            return throws([&] { Catalog::load((work / "bad.json").string()); });
        };
        CHECK(swap("\"schema\": 1", "\"schema\": 2"));
        CHECK(swap("\"file\": \"", "\"file\": \"../"));
        CHECK(swap("\"sha256\": \"", "\"sha256\": \"zz"));
        CHECK(swap("\"size\": ", "\"size\": 99999999"));
        CHECK(swap("\"url\": \"https://github.com/", "\"url\": \"https://evil.example/"));
        CHECK(swap("\"folder\": \"", "\"folder_\": \""));       // a port that does not say where its files go
        int ports = 0;
        for (auto& g : c.games) ports += g.port;
        CHECK(ports > 0 && ports < int(c.games.size()));
    }
    printf("%d passed, %d failed\n", good, bad);
    return bad != 0;
}
