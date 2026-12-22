// SPDX-License-Identifier: MIT
#include "app.h"
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <strings.h>
#include <unistd.h>
#include <algorithm>
#include <cstring>
#include <ctime>
#include <fstream>
#include "../network/http.h"
#include "../sha256.h"
#include "../version.h"

using std::string;

// Layout on the 640x480 grid
constexpr int EDGE = 22, INNER = 596, ROW = 58, VISIBLE = 5, LIST = 100;
constexpr int SETTING_ROW = 48, SETTINGS_VISIBLE = 7, SETTINGS_TOP = 62;
constexpr int OPTION = 46, OPTIONS_VISIBLE = 6;
static const char* const KEYS[] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL'", "ZXCVBNM-.:"};
enum SettingRow { Language, Theme, DefaultCard, SortBy, CacheLimit, ClearCache, Space1, Space2, DatabaseInfo, AppInfo, CreditsRow, SETTING_ROWS };

string sizeText(int64_t b) {
    char s[32];
    if (b < 1024 * 1024) snprintf(s, sizeof s, "%lld KiB", (long long)(b + 512) / 1024);
    else if (b < 1024ll * 1024 * 1024) snprintf(s, sizeof s, "%.1f MiB", b / 1048576.0);
    else snprintf(s, sizeof s, "%.1f GiB", b / 1073741824.0);
    return s;
}

App::App(Canvas& canvas, Paths p, int wakeFd) : c(canvas), paths(std::move(p)), wake(wakeFd), sound(menuVolume(paths.systemConf, paths.peelConf)), store(paths.root) {
    prefs = Settings::load(paths.state + "/settings.conf");
    color::theme(prefs.light);
    c.images.setLimit(size_t(prefs.cacheMb) << 20);
    applyLanguage();
    removeOldName();
    loadList();
    cards = store.cards();
    cleanCards();
    rescan();
    if (!problem.empty()) message(t(words::catalogBroken), "", art("empty-64"));
}

// Up to 0.1.1-dev the store was called Peel Brew 3DS. Once the new tile is in place, the old tile and its pictures go,
// but only files that are still exactly as that version put them: anything else in the menu folder stays.
void App::removeOldName() {
    const auto slash = paths.peelTile.rfind('/');
    if (slash == string::npos) return;
    const auto tiles = paths.peelTile.substr(0, slash + 1);
    if (access((tiles + "Peel Brew.sh").c_str(), F_OK)) return;
    auto same = [](const string& path, const char* sum) {
        const int fd = ::open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) return false;
        struct stat st {};
        if (fstat(fd, &st) || !S_ISREG(st.st_mode)) { ::close(fd); return false; }
        Sha256 s;
        char b[4096];
        ssize_t n;
        size_t total = 0;
        while ((n = ::read(fd, b, sizeof b)) > 0 && (total += size_t(n)) <= 65536) s.add(b, size_t(n));
        ::close(fd);
        return n == 0 && s.hex() == sum;
    };
    static const char* const tile = "dbb32020b91204af486d1141ce04b8ebbb44b34e305d2faa81050f1038bce58f";
    static const char* const art = "77870b801ec977c1089773d9191f19ee61dd8db253aff7c068223ab3d8dd833b";
    const std::pair<string, const char*> old[] = {{tiles + "Peel Brew 3DS.sh", tile},
        {tiles + "media/box/Peel Brew 3DS.png", art}, {tiles + "media/label/Peel Brew 3DS.png", art}};
    for (auto& [path, sum] : old)
        if (same(path, sum) && !unlink(path.c_str())) fprintf(stderr, "Removed the old tile file %s\n", path.c_str());
}

// ---- The list of games ---------------------------------------------------------------------------------------------

// The newer one of the list in the app and the one downloaded earlier. A damaged download never gets in the way.
void App::loadList() {
    try { catalog = Catalog::load(paths.assets + "/database/catalog.json"); }
    catch (const std::exception& e) { problem = e.what(); fprintf(stderr, "Catalogue: %s\n", e.what()); }
    const auto path = listFolder() + "/catalog.json";
    if (access(path.c_str(), F_OK)) return;
    try {
        auto own = Catalog::load(path);
        if (!problem.empty() || own.revision > catalog.revision) { catalog = std::move(own); ownList = true; problem.clear(); }
    } catch (const std::exception& e) { fprintf(stderr, "Downloaded catalogue: %s\n", e.what()); }
}

void App::lookForList() {
    const auto address = ListUpdate::address();
    if (listUpdate && listUpdate->done() && listUpdate->result() == ListUpdate::Outcome::Failed) listUpdate.reset();    // an old answer
    if (listUpdate || address.empty()) return;
    listUpdate = std::make_unique<ListUpdate>(address, paths.assets + "/database/images/", listFolder(), catalog.revision, wake);
    touch();
}

void App::finishList() {
    if (listUpdate) {
        listOutcome = listUpdate->result();
        const bool failed = listOutcome == ListUpdate::Outcome::Failed;
        if (listOutcome == ListUpdate::Outcome::Updated) {
            hits.clear();
            ownList = true;
            problem.clear();
            rescan(&listUpdate->fresh);
        }
        if (listOutcome != ListUpdate::Outcome::Current) c.images.clear();      // a picture may have changed under its name
        listFailure = failed ? listUpdate->reason() : Failure::None;
        listUpdate.reset();
        lookAgain = now + (failed ? 600 : 6 * 3600);
        reportList = askedList;
        askedList = false;
        touch();
    }
    if (reportList) {
        reportList = false;
        using O = ListUpdate::Outcome;
        sound.play(listOutcome == O::Failed ? Cue::Refused : Cue::Done);
        if (listOutcome == O::Failed) {
            const bool known = listFailure == Failure::Certificate || listFailure == Failure::CardWrite;
            message(t(words::listFailed), t(known ? failureText(listFailure) : words::listFailedNote), listFailure == Failure::CardWrite ? "" : art("offline-64"));
        }
        else message(t(listOutcome == O::Updated ? words::listUpdated : words::listCurrent), catalog.version, "");
    } else if (newerApp() && prefs.toldApp != catalog.app) {
        tellNewApp();                               // until it was closed, once for every version; the settings keep showing it
        tellingApp = true;
        deafUntil = now + 0.7;
    }
}

void App::closeMenu() {
    menus.pop_back();
    hits.clear();
    if (!tellingApp) return;
    tellingApp = false;
    prefs.toldApp = catalog.app;
    prefs.save(paths.state + "/settings.conf");
}

bool App::newerApp() const { return newerVersion(catalog.app, PEEL_BREW_VERSION); }

void App::tellNewApp() {
    message(string(t(words::newApp)) + ": " + catalog.app, string(t(words::newAppNote)) + "\ngithub.com/ievy3/Peel-Brew/releases", "");
}

string App::gamePicture(const string& name) const {
    const auto own = listFolder() + "/images/" + name;
    return ownList && !access(own.c_str(), R_OK) ? own : paths.assets + "/database/images/" + name;
}

void App::applyLanguage() {
    lang = prefs.effectiveLanguage(paths.systemConf);
    c.setKorean(lang == 1);
    touch();
}

// Hidden leftovers of a stopped download. Never while one is running.
void App::cleanCards() {
    for (auto& card : cards) {
        string error;
        if (!card.present) continue;
        if (Fd dir = store.folder(card, false, error)) Storage::cleanParts(dir.get());
    }
}

bool App::refreshCards() {
    const auto fresh = store.cards();
    const bool changed = !fresh[0].same(cards[0]) || !fresh[1].same(cards[1]);
    cards = fresh;
    if (!changed || download) return false;     // the end of a download reads everything again
    cleanCards();
    rescan();
    return true;
}

void App::resumed() {
    touch();
    if (download) return;
    if (refreshCards()) menus.clear();
    else rescan();
    hits.clear();
}

void App::rescan(Catalog* next) {
    // Both lists stay where they are, whichever tab is open.
    const string keep = cursor[list] < int(shown.size()) ? shown[size_t(cursor[list])]->id : "";
    const string file = cursor[Library] < int(files.size()) ? files[size_t(cursor[Library])].path : "";
    shown.clear();                          // they point into the list that may go now
    if (next) catalog = std::move(*next);
    files = store.scan(cards, catalog);
    for (size_t i = 0; i < files.size(); ++i) if (files[i].path == file) cursor[Library] = int(i);
    refilter(keep);
}

static string lower(string s) {
    for (char& ch : s) if (ch >= 'A' && ch <= 'Z') ch = char(ch + 32);
    return s;
}

void App::refilter(const string& keep) {
    shown.clear();
    const auto q = lower(query);
    for (auto& g : catalog.games)
        if (g.port == (list == Ports) && (category.empty() || g.category == category) && (lower(g.title).find(q) != string::npos || lower(g.developer).find(q) != string::npos)) shown.push_back(&g);
    std::sort(shown.begin(), shown.end(), [&](const Game* a, const Game* b) {
        if (prefs.newest && a->released != b->released) return a->released > b->released;
        return strcasecmp(a->title.c_str(), b->title.c_str()) < 0;
    });
    cursor[list] = first[list] = 0;
    for (size_t i = 0; i < shown.size(); ++i) if (shown[i]->id == keep) cursor[list] = int(i);
    cursor[Library] = std::max(0, std::min(cursor[Library], int(files.size()) - 1));
    move(0);
    touch();
}

void App::saveSettings() {
    if (!prefs.save(paths.state + "/settings.conf")) { message(t(words::saveFailed), "", ""); cue = Cue::Refused; }
    touch();
}

const Game* App::selected() const {
    if (listing()) return cursor[scene] < int(shown.size()) ? shown[size_t(cursor[scene])] : nullptr;
    if (scene == Library && cursor[Library] < int(files.size())) return catalog.find(files[size_t(cursor[Library])].id);
    return nullptr;
}

int App::rows(Scene s) const { return s == Discover || s == Ports ? int(shown.size()) : s == Library ? int(files.size()) : int(SETTING_ROWS); }

void App::move(int by) {
    for (int s : {int(scene)}) {
        const int n = rows(Scene(s)), page = s == Setup ? SETTINGS_VISIBLE : VISIBLE;
        if (!n) { cursor[s] = first[s] = 0; return; }
        const int to = cursor[s] + by;
        // One step past an end wraps around; a page jump stops there.
        cursor[s] = by == 1 && to >= n ? 0 : by == -1 && to < 0 ? n - 1 : std::clamp(to, 0, n - 1);
        first[s] = std::clamp(first[s], std::max(0, cursor[s] - page + 1), cursor[s]);
        first[s] = std::min(first[s], std::max(0, n - page));
    }
    touch();
}

void App::scroll(int by) {
    if (download) return;
    if (credits) { creditsLine = std::clamp(creditsLine + by, 0, creditsLast); touch(); return; }
    if (!menus.empty()) {
        auto& m = menus.back();
        const int n = int(m.options.size());
        m.first = std::clamp(m.first + by, 0, std::max(0, n - OPTIONS_VISIBLE));
        m.cursor = std::clamp(m.cursor, m.first, std::min(n - 1, m.first + OPTIONS_VISIBLE - 1));
    } else if (!searching) {
        const int n = rows(scene), page = scene == Setup ? SETTINGS_VISIBLE : VISIBLE;
        if (!n) return;
        first[scene] = std::clamp(first[scene] + by, 0, std::max(0, n - page));
        cursor[scene] = std::clamp(cursor[scene], first[scene], std::min(n - 1, first[scene] + page - 1));
    }
    touch();
}

void App::open(Menu m) {
    for (int i = 0; i < int(m.options.size()); ++i) if (m.options[size_t(i)].checked) m.cursor = i;
    while (m.cursor + 1 < int(m.options.size()) && !m.options[size_t(m.cursor)].enabled) ++m.cursor;
    m.first = std::max(0, m.cursor - OPTIONS_VISIBLE + 1);
    menus.push_back(std::move(m));
    ++opened;
    hits.clear();               // a touch still on its way belongs to the old screen
    touch();
}

void App::message(const string& title, const string& note, const string& picture) {
    Menu m;
    m.title = title; m.note = note; m.art = picture;
    m.options.push_back({t(words::close), "", false, true, {}});
    open(std::move(m));
}

void App::change(Scene s) {
    if (s == scene) return;
    scene = s;
    if (listing() && list != s) { list = s; query.clear(); category.clear(); refilter(); }      // the other list starts complete
    move(0);
}

string App::cardName(int n) const { return string(t(words::card)) + " " + std::to_string(n); }
string App::cardSpace(const Card& k) const {
    if (!k.present) return t(words::notInserted);
    return lang == 1 ? sizeText(k.free) + " " + t(words::free) : lang >= 2 ? string(t(words::free)) + " " + sizeText(k.free) : sizeText(k.free) + " free";
}

// ---- Actions -------------------------------------------------------------------------------------------------------

App::Option App::peelOption() {
    return {t(words::openPeel), t(words::openPeelNote), false, true, [this] { openPeel = quit = true; }};
}

void App::activate() {
    if (scene == Setup) return settingMenu(cursor[Setup]);
    if (scene == Library) {
        if (cursor[Library] < int(files.size())) fileMenu(LocalFile(files[size_t(cursor[Library])]));
        return;
    }
    if (auto g = selected()) gameMenu(*g);
}

void App::gameMenu(const Game& g) {
    const LocalFile* f = Storage::locate(files, g);
    if (!f || f->state == FileState::Update) return f ? chooseCard(g) : get(g);
    fileMenu(LocalFile(*f));
}

string App::needs(const Game& g) const {
    string s = string(t(words::needFiles)) + ": " + g.dataFiles + "\n" + t(words::needFolder) + ": " + cardName(1) + " › " + g.dataFolder;
    if (!g.setup[lang].empty()) s += "\n" + g.setup[lang];
    return s;
}

void App::get(const Game& g) {
    if (g.original.empty()) return chooseCard(g);
    Menu m;
    m.title = string(t(words::needOriginal)) + ": " + g.original;
    m.note = string(t(words::needNote)) + "\n" + needs(g);
    m.options.push_back({t(words::cancel), "", false, true, {}});       // reading comes before downloading
    m.options.push_back({t(words::download), sizeText(g.size), false, true, [this, &g] { chooseCard(g); }});
    open(std::move(m));
}

void App::fileMenu(const LocalFile& f) {
    Menu m;
    const Game* g = catalog.find(f.id);
    m.title = f.title;
    m.note = f.state == FileState::Yours ? t(words::yoursNote) : f.state == FileState::Changed ? t(words::changedNote)
        : f.state == FileState::Update ? t(words::updateNote) : "";
    if (f.state == FileState::Update && g) m.options.push_back({t(words::update), g->version, false, true, [this, g] { chooseCard(*g); }});
    if (!access(paths.peelTile.c_str(), F_OK)) m.options.push_back(peelOption());
    if (g && !g->original.empty()) m.options.push_back({t(words::needShow), "", false, true, [this, g] { message(string(t(words::needOriginal)) + ": " + g->original, needs(*g), ""); }});
    // The same game on the other card, unless something is already there
    if (g && f.state == FileState::Installed)
        for (auto& k : cards) if (k.present && k.number != f.card && !Storage::locate(files, *g, k.number))
            m.options.push_back({string(t(words::download)) + ": " + cardName(k.number), cardSpace(k), false, true, [this, g, k] { begin(*g, k); }});
    if (f.state == FileState::Installed || f.state == FileState::Update)
        m.options.push_back({t(words::remove), cardName(f.card), false, true, [this, f] { confirmRemove(f); }});
    m.options.push_back({t(words::close), "", false, true, {}});
    open(std::move(m));
}

void App::confirmRemove(const LocalFile& f) {
    Menu m;
    m.title = t(words::confirmRemove);
    m.note = f.title + " · " + cardName(f.card) + "\n" + t(words::removeNote);
    m.options.push_back({t(words::cancel), "", false, true, {}});       // the safe answer comes first
    m.options.push_back({t(words::remove), "", false, true, [this, f] {
        const auto done = store.remove(cards[size_t(f.card - 1)], f.relative.substr(f.relative.rfind('/') + 1));
        fprintf(stderr, "Delete %s: %d\n", f.id.c_str(), int(done));
        cards = store.cards();
        rescan();
        if (done == Storage::Removal::NotOurs) message(t(words::removeRefused), "", "");
        else if (done == Storage::Removal::Failed) message(t(words::removeFailed), "", "");
        else message(t(words::removed), f.title, "");
        cue = done == Storage::Removal::NotOurs || done == Storage::Removal::Failed ? Cue::Refused : Cue::Done;
    }});
    open(std::move(m));
}

void App::chooseCard(const Game& g) {
    refreshCards();
    const LocalFile* old = Storage::locate(files, g);
    if (old && old->state == FileState::Update) return begin(g, cards[size_t(old->card - 1)]);
    std::vector<const Card*> usable;
    for (auto& k : cards) if (k.present) usable.push_back(&k);
    if (usable.empty()) return message(t(words::noCard), t(words::noCardHint), art("empty-64"));
    for (auto k : usable) if (k->number == prefs.card && k->free >= g.size + SPARE_SPACE) return begin(g, *k);
    if (usable.size() == 1) return begin(g, *usable[0]);
    Menu m;
    m.title = t(words::chooseCard);
    m.note = g.title + " · " + sizeText(g.size);
    const Game* game = &g;
    for (auto& k : cards) {
        const bool fits = k.free >= g.size + SPARE_SPACE;
        m.options.push_back({cardName(k.number), fits ? cardSpace(k) : t(words::cardFull), false, fits, [this, game, k] { begin(*game, k); }});
    }
    m.options.push_back({t(words::cancel), "", false, true, {}});
    open(std::move(m));
}

void App::begin(const Game& g, const Card& card) {
    if (download) return;
    menus.clear();
    hits.clear();
    samples.clear();
    nextProgress = 0;
    download = std::make_unique<Download>(store, g, card, wake);
    touch();
}

void App::finish() {
    const Failure f = download->result();
    const Game* g = catalog.find(download->item().id);
    const Card card = download->target();
    download.reset();
    cards = store.cards();
    cleanCards();
    hits.clear();
    rescan();
    if (f == Failure::Cancelled || !g) return;
    sound.play(f == Failure::None ? Cue::Done : Cue::Refused);
    Menu m;
    if (f == Failure::None) {
        m.title = t(g->original.empty() ? words::done : words::installed);
        m.note = g->title + " · " + cardName(card.number) + "\n" + (g->original.empty() ? t(words::doneHint) : string(t(words::needThen)) + "\n" + needs(*g));
        if (g->original.empty()) m.art = art("done-64");
        m.options.push_back({t(words::close), "", false, true, {}});
        if (!access(paths.peelTile.c_str(), F_OK)) m.options.push_back(peelOption());
    } else {
        const bool network = f == Failure::Offline || f == Failure::Timeout || f == Failure::Certificate || f == Failure::Server || f == Failure::Address;
        m.title = t(words::failed);
        m.note = g->title + "\n" + t(failureText(f));
        m.art = network ? art("offline-64") : "";
        if (f != Failure::NameTaken) m.options.push_back({t(words::retry), "", false, true, [this, g] { chooseCard(*g); }});
        m.options.push_back({t(words::close), "", false, true, {}});
    }
    open(std::move(m));
}

void App::filterMenu() {
    Menu m;
    m.title = t(words::filter);
    const string keep = selected() ? selected()->id : "";
    for (bool newest : {false, true})
        m.options.push_back({t(newest ? words::byDate : words::byName), t(words::sort), false, true, [this, newest, keep] {
            prefs.newest = newest;
            saveSettings();
            refilter(keep);
        }});
    m.options[prefs.newest].detail += "  ●";
    auto add = [&](const string& id, const string& label) {
        int n = 0;
        for (auto& g : catalog.games) n += g.port == (list == Ports) && (id.empty() || g.category == id);
        if (!n) return;
        m.options.push_back({label, std::to_string(n), category == id, true, [this, id, keep] { category = id; refilter(keep); }});
        if (!id.empty()) if (const auto icon = art(("cat-" + id).c_str()); !access(icon.c_str(), R_OK)) m.options.back().icon = icon;
    };
    add("", t(words::all));
    for (int i = 0; i < words::CATEGORIES; ++i) add(words::categoryIds[i], t(words::category_[i]));
    open(std::move(m));
}

void App::startMenu() {
    Menu m;
    m.title = t(words::menu);
    if (auto g = selected()) m.options.push_back({g->title, t(words::select), false, true, [this] { activate(); }});
    if (!access(paths.peelTile.c_str(), F_OK)) m.options.push_back(peelOption());
    m.options.push_back({t(words::exit), "", false, true, [this] { quit = true; }});
    m.options.push_back({t(words::close), "", false, true, {}});
    open(std::move(m));
}

void App::settingMenu(int which) {
    Menu m;
    auto choice = [&](const string& label, bool on, std::function<void()> set) {
        m.options.push_back({label, "", on, true, [this, set] { set(); saveSettings(); }});
    };
    switch (which) {
    case Language: {
        m.title = t(words::language);
        choice(t(words::system), prefs.language < 0, [this] { prefs.language = -1; applyLanguage(); });
        const char* names[] = {"English", "한국어", "简体中文", "繁體中文"};
        for (int i = 0; i < 4; ++i) choice(names[i], prefs.language == i, [this, i] { prefs.language = i; applyLanguage(); });
        break;
    }
    case Theme:
        m.title = t(words::theme);
        choice(t(words::dark), !prefs.light, [this] { color::theme(prefs.light = false); });
        choice(t(words::light), prefs.light, [this] { color::theme(prefs.light = true); });
        break;
    case DefaultCard:
        m.title = t(words::defaultCard);
        choice(t(words::ask), prefs.card == 0, [this] { prefs.card = 0; });
        for (int i = 1; i <= 2; ++i) choice(cardName(i), prefs.card == i, [this, i] { prefs.card = i; });
        break;
    case SortBy:
        m.title = t(words::sort);
        choice(t(words::byName), !prefs.newest, [this] { prefs.newest = false; refilter(); });
        choice(t(words::byDate), prefs.newest, [this] { prefs.newest = true; refilter(); });
        break;
    case CacheLimit:
        m.title = t(words::imageCache);
        for (int mb : {4, 8, 16}) choice(std::to_string(mb) + " MiB", prefs.cacheMb == mb, [this, mb] { prefs.cacheMb = mb; c.images.setLimit(size_t(mb) << 20); });
        break;
    case ClearCache:
        c.images.clear();
        cue = Cue::Done;
        return message(t(words::cleared), "", "");
    case DatabaseInfo:
        m.title = t(words::database);
        m.note = t(words::listNote);
        m.options.push_back({t(words::checkNow), listUpdate ? t(words::checking) : "", false, true, [this] { askedList = true; lookForList(); }});
        m.options.push_back({t(words::checkOnOpen), "", prefs.lookForList, true, [this] { prefs.lookForList = !prefs.lookForList; saveSettings(); }});
        m.options.push_back({t(words::close), "", false, true, {}});
        open(std::move(m));
        menus.back().cursor = 0;            // the dot marks a switch here, not the current choice
        return;
    case AppInfo:
        if (newerApp()) tellNewApp();
        return;
    case CreditsRow:
        credits = true; creditsLine = 0;
        return touch();
    default: return;
    }
    open(std::move(m));
}

// ---- Input ---------------------------------------------------------------------------------------------------------

void App::typeKey(const string& key) {
    if (key == "<") { if (!query.empty()) query.pop_back(); }
    else if (query.size() < 24 && !(key == " " && query.empty())) query += key;
    refilter();
}

// What a press changed decides its sound: something opened or chosen, something closed, or only the cursor moved.
App::Look App::look() const {
    Look l;
    const bool menu = !menus.empty();
    l.place = {int(scene), cursor[scene], first[scene], menu ? menus.back().cursor : -1, menu ? menus.back().first : -1,
        searching ? keyRow : -1, searching ? keyCol : -1, creditsLine};
    l.open = {long(menus.size()), opened, searching, credits, bool(download), quit, openPeel, long(std::hash<string>()(query)),
        long(std::hash<string>()(category)), prefs.newest, prefs.light, prefs.language, prefs.card, prefs.cacheMb, prefs.lookForList};
    return l;
}

void App::react(const Look& before, Button b) {
    Cue said = cue;
    cue = Cue::None;
    if (said == Cue::None) {
        const Look after = look();
        if (after.open != before.open) said = b == Button::B ? Cue::Back : Cue::Select;
        else if (after.place != before.place) said = Cue::Move;
    }
    sound.play(said);
}

void App::press(Button b) {
    if (tapping) { tapped = b; return handle(b); }       // a button drawn on the screen: the tap sounds once, as that button
    const Look before = look();
    cue = Cue::None;
    handle(b);
    react(before, b);
}

void App::handle(Button b) {
    if (b == Button::None || (!menus.empty() && now < deafUntil)) return;
    if (download) {
        if (b == Button::B && !download->done()) { download->cancel(); touch(); cue = Cue::Back; }
        return;
    }
    if (credits) {
        if (b == Button::B || b == Button::A) { credits = false; touch(); }
        else if (b == Button::Up || b == Button::Down) scroll(b == Button::Up ? -1 : 1);
        return;
    }
    if (!menus.empty()) {
        auto& m = menus.back();
        const int n = int(m.options.size());
        if (b == Button::B) { closeMenu(); return touch(); }
        if (b == Button::Up || b == Button::Down) {
            for (int i = 0; i < n; ++i) {
                m.cursor = (m.cursor + (b == Button::Up ? n - 1 : 1)) % n;
                if (m.options[size_t(m.cursor)].enabled) break;
            }
            m.first = std::clamp(m.first, std::max(0, m.cursor - OPTIONS_VISIBLE + 1), m.cursor);
        }
        if (b == Button::A || b == Button::Start) {
            const auto o = m.options[size_t(m.cursor)];
            if (!o.enabled) { cue = Cue::Refused; return; }
            if (!o.run) cue = Cue::Back;            // Close, Cancel
            closeMenu();
            if (o.run) o.run();
        }
        return touch();
    }
    if (searching) {
        const int last = 4;
        switch (b) {
        case Button::Up: keyRow = (keyRow + last) % (last + 1); break;
        case Button::Down: keyRow = (keyRow + 1) % (last + 1); break;
        case Button::Left: keyCol = (keyCol + 9) % 10; break;
        case Button::Right: keyCol = (keyCol + 1) % 10; break;
        case Button::A:
            if (keyRow < last) typeKey(string(1, KEYS[keyRow][keyCol]));
            else if (keyCol < 5) typeKey(" ");
            else if (keyCol < 7) typeKey("<");
            else searching = false;
            break;
        case Button::X: typeKey("<"); break;
        case Button::Y: typeKey(" "); break;
        case Button::B: case Button::Start: searching = false; break;
        default: break;
        }
        if (keyRow == last && (b == Button::Left || b == Button::Right)) {      // three wide keys: jump between them
            static const int next[10] = {0, 5, 5, 5, 5, 5, 8, 8, 8, 8}, back[10] = {0, 0, 0, 0, 0, 0, 5, 5, 5, 5};
            const int from = (keyCol + (b == Button::Left ? 1 : 9)) % 10;
            keyCol = b == Button::Right ? (from >= 7 ? 0 : next[std::min(9, from + 1)]) : (from < 5 ? 8 : back[from < 7 ? 5 : 8]);
            if (b == Button::Left && from >= 5 && from < 7) keyCol = 0;
        }
        return touch();
    }
    switch (b) {
    case Button::Up: move(-1); break;
    case Button::Down: move(1); break;
    case Button::Left: move(scene == Setup ? -SETTINGS_VISIBLE : -VISIBLE); break;
    case Button::Right: move(scene == Setup ? SETTINGS_VISIBLE : VISIBLE); break;
    case Button::L: change(Scene((scene + SCENES - 1) % SCENES)); break;
    case Button::R: change(Scene((scene + 1) % SCENES)); break;
    case Button::A: activate(); break;
    case Button::B:
        if (listing() && (!query.empty() || !category.empty())) { query.clear(); category.clear(); refilter(); }
        else if (scene != Discover) change(Discover);
        else quit = true;
        break;
    case Button::X: if (!listing()) change(Discover); searching = true; keyRow = 1; keyCol = 0; move(0); break;
    case Button::Y: if (listing()) filterMenu(); break;
    case Button::Start: startMenu(); break;
    case Button::None: break;
    }
    touch();
}

void App::tap(int x, int y) {
    const Look before = look();
    cue = Cue::None;
    tapping = true;
    tapped = Button::None;
    // The last one drawn is on top.
    for (size_t i = hits.size(); i-- > 0;) {
        const auto& h = hits[i];
        if (x < h.x || y < h.y || x >= h.x + h.w || y >= h.y + h.h) continue;
        const auto run = h.run;
        if (run) run();
        touch();
        break;
    }
    tapping = false;
    react(before, tapped);
}

void App::tick(double time) {
    now = time;
    if (download) {
        if (download->done()) return finish();
        if (now >= nextProgress) {
            nextProgress = now + 0.25;
            const int64_t got = download->bytes();
            if (!samples.empty() && got < samples.back().second) samples.clear();       // started over
            samples.push_back({now, got});
            while (samples.size() > 12) samples.pop_front();
            dirty[1] = true;
        }
    }
    if (now >= nextCards) {
        nextCards = now + 3;
        if (refreshCards()) { menus.clear(); hits.clear(); }
        const bool up = networkUp();
        if (up != online) { online = up; dirty[0] = true; }
        if (online && prefs.lookForList && now >= lookAgain) lookForList();
    }
    if (quiet() && (!listUpdate || listUpdate->done())) finishList();
    if (const long m = long(::time(nullptr) / 60); m != minute) { minute = m; dirty[0] = true; }
}

double App::nextTick(double time) const {
    double next = download ? std::min(nextProgress, nextCards) : nextCards;
    if (deafUntil > now) next = std::min(next, deafUntil);
    return std::max(0.0, next - time);
}

// ---- Drawing: top screen -------------------------------------------------------------------------------------------

void App::draw() {
    if (dirty[0]) { c.clear(0); drawTop(); }
    if (dirty[1]) { c.clear(1); hits.clear(); drawBottom(); }
    dirty[0] = dirty[1] = false;
}

void App::drawHeader() {
    int x = EDGE + 2;
    if (c.px(40) >= 64) { c.picture(0, art("icon"), EDGE, 13, 40, 40, true); x = 72; }
    c.label(0, "Peel", x, 19, 23, color::paper, 80);
    c.label(0, "Brew", x + c.measure("Peel ", 23), 19, 23, color::orange, 80);
    char clock[8] = "";
    const time_t at = ::time(nullptr);
    tm local {};
    localtime_r(&at, &local);
    strftime(clock, sizeof clock, "%H:%M", &local);
    c.label(0, clock, 546, 22, 17, color::paper, 72, 2);
    int right = 548;
#ifdef PEEL_BREW_TEST
    const char* power = nullptr;
#else
    const char* power = "/sys/class/power_supply";
#endif
    if (DIR* d = power ? opendir(power) : nullptr) {
        while (auto e = readdir(d)) {
            string type;
            int level = -1;
            const string dir = string(power) + "/" + e->d_name;
            if (e->d_name[0] != '.' && std::ifstream(dir + "/type") >> type && type == "Battery" &&
                std::ifstream(dir + "/capacity") >> level && level >= 0 && level <= 100) {
                c.label(0, std::to_string(level) + "%", right - 58, 23, 15, level < 15 ? color::bad : color::muted, 58, 2);
                right -= 68;
                break;
            }
        }
        closedir(d);
    }
    if (online) {
        for (int i = 0; i < 4; ++i) c.box(0, right - 24 + i * 6, 34 - i * 4, 4, 6 + i * 4, 1, color::good);
    } else c.label(0, t(words::offline), right - 110, 23, 15, color::bad, 110, 2);
}

void App::drawTop() {
    drawHeader();
    if (download) { drawGame(download->item(), nullptr); return; }
    if (searching) return drawMatches();
    if (scene == Setup || credits) return drawAbout();
    if (scene == Library && cursor[Library] < int(files.size())) {
        const auto& f = files[size_t(cursor[Library])];
        if (auto g = catalog.find(f.id)) drawGame(*g, &f);
        else drawFile(f);
        return;
    }
    if (auto g = selected()) return drawGame(*g, Storage::locate(files, *g));
    if (!c.picture(0, art("icon"), 220, 150, 200, 200, true)) c.label(0, "Peel Brew", EDGE, 230, 25, color::muted, INNER, 1);
}

std::pair<const Text*, uint32_t> App::state(const Game&, const LocalFile* f) const {
    if (!f) return {&words::get, color::orange};
    switch (f->state) {
    case FileState::Installed: return {&words::installed, color::good};
    case FileState::Update: return {&words::update, color::fair};
    case FileState::Changed: return {&words::changed, color::muted};
    case FileState::Yours: return {&words::yours, color::cream};
    }
    return {&words::get, color::orange};
}

static uint32_t gradeColor(Grade g) {
    return g == Grade::Playable ? color::good : g == Grade::Partial ? color::fair : g == Grade::Broken ? color::bad : color::muted;
}

bool App::gameIcon(int s, const Game& g, int x, int y, int side) {
    if (!g.icon.empty() && c.picture(s, gamePicture(g.icon), x, y, side, side, false)) return true;
    return c.picture(s, art("thumb-48"), x, y, side, side, true);
}

void App::drawGame(const Game& g, const LocalFile* f) {
    // Two 3DS screens on top of each other are 400x480: exactly this box on the RG DS Plus.
    c.box(0, EDGE, 62, 250, 300, 10, color::card);
    if (g.screenshot.empty() || !c.picture(0, gamePicture(g.screenshot), EDGE, 62, 250, 300, false)) {
        c.picture(0, art("shot-200x120"), EDGE, 62, 250, 230, true);
        gameIcon(0, g, EDGE + 101, 296, 48);
    }
    const int x = 292, width = 618 - x;
    const auto title = c.wrap(g.title, 24, width, 2);
    int y = 57;         // capitals level with the top of the picture
    for (auto& line : title) { c.text(0, line, x, y, 24, color::paper, width); y += 31; }
    c.text(0, g.developer, x, y + 2, 16, color::muted, width);
    y += 34;
    auto fact = [&](const Text& name, const string& value, uint32_t ink = color::paper) {
        c.label(0, t(name), x, y, 15, color::muted, 118);
        c.text(0, value, x + 122, y, 15, ink, width - 122);
        y += 25;
    };
    fact(words::version, g.version + "  ·  " + g.released);
    fact(words::category, t(categoryText(g.category)));
    fact(words::size, sizeText(g.size));
    fact(words::players, g.players);
    fact(words::license, g.license);
    if (f) fact(words::file, cardName(f->card) + "  ·  " + t(*state(g, f).first), state(g, f).second);

    // Compatibility
    y = title.size() > 1 && f ? 310 : 304;
    c.box(0, x, y, width, 362 - y, 10, color::card);
    c.box(0, x + 14, y + 13, 10, 10, 5, gradeColor(g.grade));
    c.label(0, t(words::compat), x + 34, y + 9, 15, color::muted, 154);
    c.label(0, t(words::grade[int(g.grade)]), x + 190, y + 9, 15, gradeColor(g.grade), width - 204, 2);
    c.text(0, g.testDate.empty() ? t(words::notTested) : "Peel " + g.testPeel + "  ·  " + g.testDevice + "  ·  " + g.testDate, x + 14, y + 31, 13, color::muted, width - 28);

    const bool issues = !g.issues[lang].empty();
    if (!g.original.empty()) {          // the warning matters more than the controls
        const int lines = c.paragraph(0, g.description[lang], EDGE, 369, 15, 20, color::paper, INNER, 2);
        c.paragraph(0, string(t(words::needOriginal)) + ": " + g.original + "\n" + t(words::needFiles) + ": " + g.dataFiles, EDGE, 369 + lines * 20 + 4, 15, 20, color::fair, INNER, 3);
        return;
    }
    const int lines = c.paragraph(0, g.description[lang], EDGE, 371, 16, 22, color::paper, INNER, 3);
    const string note = string(t(issues ? words::knownIssues : words::controls)) + ": " + (issues ? g.issues[lang] : g.controls);
    c.paragraph(0, note, EDGE, 371 + lines * 22 + 4, 14, 18, issues ? color::fair : color::muted, INNER, 2);
}

void App::drawFile(const LocalFile& f) {
    c.picture(0, art("thumb-48"), 270, 110, 100, 100, true);
    c.paragraph(0, f.title, 60, 226, 24, 32, color::paper, 520, 2, 1);
    c.text(0, cardName(f.card) + "  ·  " + sizeText(f.size), 60, 300, 16, color::muted, 520, 1);
    c.text(0, "roms/3ds/" + f.relative, 60, 326, 14, color::muted, 520, 1);
    c.paragraph(0, t(f.state == FileState::Changed ? words::changedNote : f.state == FileState::Yours ? words::yoursNote : words::unlistedNote), 60, 372, 16, 24, color::cream, 520, 3, 1);
}

void App::drawAbout() {
    c.picture(0, art("icon"), EDGE, 62, 130, 130, true);
    c.label(0, "Peel Brew", 176, 84, 26, color::paper, 440);
    c.label(0, PEEL_BREW_VERSION "  ·  NP", 176, 120, 16, color::muted, 440);
    c.text(0, t(words::homebrewNote), 176, 150, 15, color::cream, 440);
    c.label(0, t(words::storage), EDGE, 208, 17, color::orange, INNER);
    int y = 236;
    for (auto& k : cards) {
        c.box(0, EDGE, y, INNER, 46, 10, color::card);
        c.label(0, cardName(k.number), EDGE + 16, y + 13, 17, color::paper, 120);
        c.label(0, cardSpace(k), 400, y + 14, 15, k.present ? color::paper : color::muted, 202, 2);
        if (k.present && k.total > 0) {
            c.box(0, 168, y + 19, 220, 8, 4, color::line);
            c.box(0, 168, y + 19, std::max(8, int(220 * (k.total - k.free) / k.total)), 8, 4, color::orange);
        }
        y += 54;
    }
    y = 356;
    for (int i = 1; i <= 3; ++i) y += 20 * c.paragraph(0, CREDITS[i], EDGE, y, 14, 20, color::muted, INNER, 2) + 3;
}

void App::drawMatches() {
    c.label(0, string(t(words::games)) + "  " + std::to_string(shown.size()), EDGE, 68, 17, color::orange, INNER);
    int y = 100;
    for (size_t i = 0; i < shown.size() && i < 6; ++i, y += 60) {
        c.box(0, EDGE, y, INNER, 54, 10, color::card);
        gameIcon(0, *shown[i], EDGE + 5, y + 5, 44);
        c.text(0, shown[i]->title, 82, y + 7, 18, color::paper, 518);
        c.text(0, shown[i]->developer, 82, y + 31, 14, color::muted, 518);
    }
    if (shown.empty()) c.label(0, t(words::noResults), EDGE, 230, 20, color::muted, INNER, 1);
}

// ---- Drawing: bottom screen ----------------------------------------------------------------------------------------

void App::drawBottom() {
    if (download) return drawProgress();
    if (credits) return drawCredits();
    if (!menus.empty()) return drawMenu(menus.back());
    if (searching) return drawKeyboard();
    drawTabs();
    if (listing()) drawDiscover();
    else if (scene == Library) drawLibrary();
    else drawSettings();
}

void App::drawTabs() {
    const Text* names[] = {&words::discover, &words::ports, &words::library, &words::settings};
    auto key = [&](int x, const char* name, Button b) {
        c.box(1, x, 14, 34, 34, 8, color::raised);
        c.label(1, name, x, 21, 16, color::muted, 34, 1);
        hit(x, 6, 40, 48, [this, b] { press(b); });
    };
    key(EDGE, "L", Button::L);
    key(584, "R", Button::R);
    for (int i = 0; i < SCENES; ++i) {
        const int x = 64 + i * 129;
        if (i == scene) { c.box(1, x, 14, 125, 34, 10, color::roast); c.box(1, x + 38, 45, 50, 3, 1, color::orange); }
        c.label(1, t(*names[i]), x + 4, 21, 17, i == scene ? color::orange : color::muted, 117, 1);
        hit(x, 6, 127, 48, [this, i] { change(Scene(i)); });
    }
}

void App::row(int index, int y, int height, bool on, std::function<void()> run) {
    if (on) c.frame(1, EDGE, y, INNER, height, 10, 2, color::orange, color::roast);
    else c.box(1, EDGE, y, INNER, height, 10, color::card);
    // The first touch selects, a touch on the selected row opens it.
    hit(EDGE, y, INNER, height + 4, [this, index, run] {
        if (cursor[scene] == index) { run(); return; }
        cursor[scene] = index;
    });
}

void App::chip(int right, int y, const string& label, uint32_t ink, uint32_t paper) {
    const int width = std::min(120, c.measure(label, 14) + 22);
    c.box(1, right - width, y, width, 26, 13, paper);
    c.label(1, label, right - width + 8, y + 5, 14, ink, width - 16, 1);
}

void App::drawPosition(int count) {
    if (count <= VISIBLE) return;
    const int f = first[scene], track = VISIBLE * ROW - 4, size = std::max(20, track * VISIBLE / count);
    c.box(1, 624, LIST, 4, track, 2, color::card);
    c.box(1, 624, LIST + (track - size) * f / (count - VISIBLE), 4, size, 2, color::orange);
    c.label(1, std::to_string(cursor[scene] + 1) + " / " + std::to_string(count), EDGE, 395, 14, color::muted, INNER, 1);
}

void App::drawEmpty(const Text& title, const Text& hint, const char* picture) {
    c.picture(1, art(picture), 260, 130, 120, 120, true);
    c.label(1, t(title), EDGE, 268, 20, color::paper, INNER, 1);
    c.label(1, t(hint), EDGE, 300, 15, color::muted, INNER, 1);
}

void App::drawDiscover() {
    // Search box and the active filter
    c.box(1, EDGE, 58, 410, 34, 10, color::raised);
    c.text(1, query.empty() ? t(words::search) : query, 40, 65, 16, query.empty() ? color::muted : color::paper, 374);
    hit(EDGE, 56, 412, 40, [this] { press(Button::X); });
    c.box(1, 440, 58, 178, 34, 10, category.empty() ? color::raised : color::roast);
    c.label(1, category.empty() ? t(words::all) : t(categoryText(category)), 448, 65, 16, category.empty() ? color::muted : color::orange, 162, 1);
    hit(438, 56, 182, 40, [this] { press(Button::Y); });
    if (shown.empty()) drawEmpty(words::noResults, words::noResultsHint, "empty-64");
    for (int i = first[scene]; i < int(shown.size()) && i < first[scene] + VISIBLE; ++i) {
        const Game& g = *shown[size_t(i)];
        const int y = LIST + (i - first[scene]) * ROW;
        row(i, y, ROW - 4, i == cursor[scene], [this] { activate(); });
        gameIcon(1, g, EDGE + 5, y + 5, 44);
        c.text(1, g.title, 82, y + 7, 18, color::paper, 388);
        c.box(1, 82, y + 35, 8, 8, 4, gradeColor(g.grade));
        c.text(1, string(t(words::grade[int(g.grade)])) + "  ·  " + g.developer + "  ·  " + sizeText(g.size), 96, y + 31, 13, color::muted, 374);
        const auto s = state(g, Storage::locate(files, g));
        const bool act = s.first == &words::get || s.first == &words::update;
        chip(608, y + 14, t(*s.first), act ? color::ink : s.second, act ? s.second : color::raised);
    }
    drawPosition(int(shown.size()));
    const bool plain = scene == Discover && query.empty() && category.empty();
    hints({{"B", t(plain ? words::exit : words::back), [this] { press(Button::B); }}, {"X", t(words::find), [this] { press(Button::X); }},
           {"Y", t(words::filter), [this] { press(Button::Y); }}, {"A", t(words::select), [this] { press(Button::A); }}});
}

void App::drawLibrary() {
    int ours = 0;
    for (auto& f : files) ours += f.state == FileState::Installed || f.state == FileState::Update;
    c.label(1, string(t(words::installed)) + " " + std::to_string(ours) + "   ·   " + t(words::yours) + " " + std::to_string(int(files.size()) - ours), EDGE, 67, 15, color::muted, 588);
    if (files.empty()) drawEmpty(words::emptyLibrary, words::emptyLibraryHint, "empty-64");
    for (int i = first[Library]; i < int(files.size()) && i < first[Library] + VISIBLE; ++i) {
        const auto& f = files[size_t(i)];
        const int y = LIST + (i - first[Library]) * ROW;
        row(i, y, ROW - 4, i == cursor[Library], [this] { activate(); });
        if (auto g = catalog.find(f.id)) gameIcon(1, *g, EDGE + 5, y + 5, 44);
        else c.picture(1, art("thumb-48"), EDGE + 5, y + 5, 44, 44, true);
        c.text(1, f.title, 82, y + 7, 18, color::paper, 388);
        c.text(1, cardName(f.card) + "  ·  " + (f.version.empty() ? "" : f.version + "  ·  ") + sizeText(f.size), 82, y + 31, 13, color::muted, 388);
        const auto s = state(Game(), &f);
        chip(608, y + 14, t(*s.first), f.state == FileState::Update ? color::ink : s.second, f.state == FileState::Update ? s.second : color::raised);
    }
    drawPosition(int(files.size()));
    hints({{"B", t(words::back), [this] { press(Button::B); }}, {"START", t(words::menu), [this] { press(Button::Start); }},
           {"A", t(words::select), [this] { press(Button::A); }}});
}

void App::drawSettings() {
    for (int i = first[Setup]; i < SETTING_ROWS && i < first[Setup] + SETTINGS_VISIBLE; ++i) {
        const int y = SETTINGS_TOP + (i - first[Setup]) * SETTING_ROW;
        const Text* name = nullptr;
        string value;
        switch (i) {
        case Language: { const char* own[] = {"English", "한국어", "简体中文", "繁體中文"}; name = &words::language; value = prefs.language < 0 ? t(words::system) : own[prefs.language]; break; }
        case Theme: name = &words::theme; value = t(prefs.light ? words::light : words::dark); break;
        case DefaultCard: name = &words::defaultCard; value = prefs.card ? cardName(prefs.card) : t(words::ask); break;
        case SortBy: name = &words::sort; value = t(prefs.newest ? words::byDate : words::byName); break;
        case CacheLimit: name = &words::imageCache; value = std::to_string(prefs.cacheMb) + " MiB"; break;
        case ClearCache: name = &words::clearCache; value = sizeText(int64_t(c.images.used())); break;
        case Space1: case Space2: value = cardSpace(cards[size_t(i - Space1)]); break;
        case DatabaseInfo: name = &words::database; value = listUpdate ? t(words::checking) : catalog.version + "  ·  " + catalog.content; break;
        case AppInfo: name = &words::app; value = newerApp() ? string(PEEL_BREW_VERSION) + "  →  " + catalog.app : PEEL_BREW_VERSION; break;
        case CreditsRow: name = &words::credits; break;
        }
        const bool info = i == Space1 || i == Space2 || (i == AppInfo && !newerApp());
        row(i, y, SETTING_ROW - 5, i == cursor[Setup], [this] { activate(); });
        c.label(1, name ? t(*name) : cardName(i - Space1 + 1), EDGE + 16, y + 11, 17, color::paper, 290);
        c.label(1, value, 336, y + 12, 15, info ? color::muted : color::orange, 266, 2);
    }
    const int track = SETTINGS_VISIBLE * SETTING_ROW - 5, size = track * SETTINGS_VISIBLE / SETTING_ROWS;
    c.box(1, 624, SETTINGS_TOP, 4, track, 2, color::card);
    c.box(1, 624, SETTINGS_TOP + (track - size) * first[Setup] / (SETTING_ROWS - SETTINGS_VISIBLE), 4, size, 2, color::orange);
    hints({{"B", t(words::back), [this] { press(Button::B); }}, {"START", t(words::menu), [this] { press(Button::Start); }},
           {"A", t(words::select), [this] { press(Button::A); }}});
}

void App::hints(const std::vector<std::tuple<const char*, string, std::function<void()>>>& list) {
    const int n = int(list.size()), width = (INNER - 8 * (n - 1)) / n;
    for (int i = 0; i < n; ++i) {
        const auto& [key, label, run] = list[size_t(i)];
        const int x = EDGE + i * (width + 8), cap = std::max(26, c.measure(key, 14) + 14);
        const bool main = i == n - 1 && n > 1;
        c.box(1, x, 420, width, 44, 12, main ? color::orange : color::raised);
        c.box(1, x + 9, 429, cap, 26, 8, main ? color::ink : color::line);
        c.label(1, key, x + 9, 434, 14, main ? color::orange : color::paper, cap, 1);
        c.label(1, label, x + cap + 13, 432, 17, main ? color::ink : color::paper, width - cap - 20, 1);
        hit(x - 4, 412, width + 8, 60, run);
    }
}

void App::drawMenu(Menu& m) {
    int y = 22;
    if (!m.art.empty() && c.picture(1, m.art, 260, 16, 120, 100, true)) y = 118;
    const int big = m.options.size() > 4 || m.note.empty() ? 1 : 2;
    y += 32 * c.paragraph(1, m.title, 40, y, 23, 32, color::paper, 560, big, 1) + 6;
    if (!m.note.empty()) y += 23 * c.paragraph(1, m.note, 50, y, 16, 23, color::muted, 540, 8, 1) + 8;
    const int count = std::min(OPTIONS_VISIBLE, int(m.options.size()));
    y = std::max(y, (412 - count * OPTION) / 2);
    y = std::min(y, 412 - count * OPTION);
    for (int i = m.first; i < int(m.options.size()) && i < m.first + count; ++i) {
        const auto& o = m.options[size_t(i)];
        const int top = y + (i - m.first) * OPTION;
        const bool on = i == m.cursor;
        if (on) c.frame(1, 60, top, 520, OPTION - 6, 10, 2, color::orange, color::roast);
        else c.box(1, 60, top, 520, OPTION - 6, 10, color::card);
        if (o.checked) c.box(1, 74, top + 16, 8, 8, 4, color::orange);
        const int detail = o.detail.empty() ? 0 : std::min(230, c.measure(o.detail, 14) + 4);
        if (!o.icon.empty()) c.picture(1, o.icon, 92, top + 2, 36, 36, true);
        const int from = o.icon.empty() ? 92 : 136;
        c.text(1, o.label, from, top + 10, 17, o.enabled ? color::paper : color::muted, 562 - from - detail);
        if (detail) c.text(1, o.detail, 566 - detail, top + 11, 14, o.enabled ? color::muted : color::bad, detail, 2);
        hit(60, top, 520, OPTION, [this, i] {
            if (menus.empty() || size_t(i) >= menus.back().options.size() || !menus.back().options[size_t(i)].enabled) return;
            menus.back().cursor = i;
            press(Button::A);
        });
    }
    if (int(m.options.size()) > count) c.label(1, std::to_string(m.cursor + 1) + " / " + std::to_string(m.options.size()), 586, y, 12, color::muted, 50);
    hints({{"B", t(words::back), [this] { press(Button::B); }}, {"A", t(words::select), [this] { press(Button::A); }}});
}

void App::drawKeyboard() {
    c.box(1, EDGE, 16, INNER, 50, 12, color::raised);
    c.text(1, query.empty() ? t(words::search) : query + "_", 40, 29, 20, query.empty() ? color::muted : color::paper, 430);
    c.label(1, std::to_string(shown.size()), 520, 31, 17, color::orange, 84, 2);
    auto key = [&](int x, int y, int width, const string& label, bool on, std::function<void()> run) {
        c.box(1, x, y, width, 58, 10, on ? color::orange : color::card);
        c.label(1, label, x + 3, y + 17, 20, on ? color::ink : color::paper, width - 6, 1);
        hit(x - 3, y - 3, width + 6, 64, std::move(run));
    };
    for (int r = 0; r < 4; ++r) for (int k = 0; k < 10; ++k) {
        const string s(1, KEYS[r][k]);
        key(EDGE + k * 60, 78 + r * 64, 56, s, keyRow == r && keyCol == k, [this, s, r, k] { keyRow = r; keyCol = k; typeKey(s); });
    }
    key(EDGE, 334, 296, t(words::space), keyRow == 4 && keyCol < 5, [this] { typeKey(" "); });
    key(322, 334, 116, t(words::erase), keyRow == 4 && keyCol >= 5 && keyCol < 7, [this] { typeKey("<"); });
    key(442, 334, 176, t(words::show), keyRow == 4 && keyCol >= 7, [this] { searching = false; });
    hints({{"B", t(words::back), [this] { press(Button::B); }}, {"X", t(words::erase), [this] { press(Button::X); }},
           {"Y", t(words::space), [this] { press(Button::Y); }}, {"A", t(words::type), [this] { press(Button::A); }}});
}

void App::drawCredits() {
    c.label(1, t(words::credits), EDGE, 22, 22, color::paper, INNER);
    std::vector<string> lines;
    for (auto p = CREDITS; *p; ++p) {
        for (auto& l : c.wrap(*p, 15, INNER - 12)) lines.push_back(l);
        lines.push_back("");
    }
    const int visible = 16, last = std::max(0, int(lines.size()) - visible);
    creditsLine = std::min(creditsLine, last);
    creditsLast = last;
    for (int i = 0; i < visible && creditsLine + i < int(lines.size()); ++i) c.text(1, lines[size_t(creditsLine + i)], EDGE, 62 + i * 21, 15, color::muted, INNER - 8);
    if (last) {
        const int track = visible * 21, size = track * visible / int(lines.size());
        c.box(1, 624, 62, 4, track, 2, color::card);
        c.box(1, 624, 62 + (track - size) * creditsLine / last, 4, size, 2, color::orange);
    }
    hints({{"B", t(words::back), [this] { press(Button::B); }}});
}

void App::drawProgress() {
    const Game& g = download->item();
    const int64_t got = download->bytes();
    const int percent = int(got * 100 / g.size);
    const bool check = download->verifying(), again = download->attempt() > 1 && !check && (samples.size() < 2 || samples.back().second == samples.front().second);
    c.picture(1, art(("brew-" + std::to_string(std::min(5, percent / 17)) ).c_str()), 260, 26, 120, 120, true);
    c.label(1, t(check ? words::verifying : again ? words::attempt : words::downloading), EDGE, 156, 17, again ? color::fair : color::muted, INNER, 1);
    c.text(1, g.title, 40, 184, 24, color::paper, 560, 1);
    c.box(1, 74, 232, 420, 18, 9, color::raised);
    if (got > 0) c.box(1, 74, 232, std::max(18, int(420 * got / g.size)), 18, 9, color::orange);
    c.label(1, std::to_string(percent) + "%", 506, 230, 18, color::paper, 60, 2);
    c.label(1, sizeText(got) + " / " + sizeText(g.size), EDGE, 268, 17, color::paper, INNER, 1);
    int64_t speed = 0;
    if (samples.size() > 1 && samples.back().first > samples.front().first)
        speed = int64_t(double(samples.back().second - samples.front().second) / (samples.back().first - samples.front().first));
    c.label(1, check ? " " : sizeText(speed) + "/s", EDGE, 296, 17, color::orange, INNER, 1);
    const Card& live = cards[size_t(download->target().number - 1)];
    c.label(1, cardName(live.number) + "  ·  " + cardSpace(live), EDGE, 340, 15, color::muted, INNER, 1);
    hints({{"B", t(words::cancel), [this] { press(Button::B); }}});
}
