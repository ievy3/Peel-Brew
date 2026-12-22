// SPDX-License-Identifier: MIT
// The store's screens and what the buttons do. Knows nothing about the panels or the input devices.
#pragma once
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include "../database/catalog.h"
#include "../database/update.h"
#include "../download/download.h"
#include "../settings.h"
#include "../storage/storage.h"
#include "canvas.h"
#include "sound.h"
#include "strings.h"

enum class Button { None, Up, Down, Left, Right, A, B, X, Y, L, R, Start };

struct Paths {
    std::string assets = ".", state = "/data/peel-brew", systemConf = "/data/banana/settings.conf",
        peelTile = "/data/store/tiles/Peel 3DS.sh", peelConf = "/data/peel/settings.conf", root;       // root: prefix for the cards, tests only
};

class App {
public:
    App(Canvas& canvas, Paths paths, int wakeFd);
    void press(Button b);
    void tap(int x, int y);             // bottom screen, grid units
    void scroll(int rows);
    void resumed();                     // after sleep: the cards may be others now
    void tick(double now);              // seconds, monotonic
    double nextTick(double now) const;  // seconds until tick has something to do
    void draw();                        // the screens marked below
    bool dirty[2] = {true, true};
    bool quit = false, openPeel = false;
    bool busy() const { return bool(download); }
    bool checking() const { return listUpdate || reportList; }
    void stopChecking() { listUpdate.reset(); sound.stop(); }      // before Peel 3DS takes this process over
#ifndef PEEL_BREW_DEVICE
    const std::vector<Cue>& sounds() const { return sound.played; }
#endif

private:
    enum Scene { Discover, Ports, Library, Setup, SCENES };
    struct Option { std::string label, detail; bool checked = false, enabled = true; std::function<void()> run; std::string icon = {}; };
    struct Menu { std::string title, note, art; std::vector<Option> options; int cursor = 0, first = 0; };
    struct Hit { int x, y, w, h; std::function<void()> run; };

    Canvas& c;
    const Paths paths;
    const int wake;
    Sound sound;
    Cue cue = Cue::None;                // what an action said about itself; otherwise the change on screen decides
    bool tapping = false;               // a tap is running what it touched
    Button tapped = Button::None;       // the button that tap pressed, if any
    Storage store;
    Settings prefs;
    Catalog catalog;
    std::string problem;                // the catalogue could not be read
    std::vector<Card> cards;
    std::vector<LocalFile> files;
    int lang = 0;

    Scene scene = Discover, list = Discover;        // list: which of the two lists "shown" holds
    std::vector<const Game*> shown;
    int cursor[SCENES] = {}, first[SCENES] = {};
    std::string query, category;
    bool searching = false, credits = false;
    int keyRow = 1, keyCol = 0, creditsLine = 0, creditsLast = 1 << 20;     // creditsLast: known once drawn
    std::vector<Menu> menus;
    long opened = 0;                    // menus opened so far: one menu taking another's place is still news
    std::vector<Hit> hits;

    std::unique_ptr<Download> download;
    std::deque<std::pair<double, int64_t>> samples;
    double now = 0, nextCards = 0, nextProgress = 0;
    long minute = -1;
    bool online = true;

    std::unique_ptr<ListUpdate> listUpdate;         // looking for a newer list, or done and waiting for a quiet moment
    bool ownList = false;                           // the list in use was downloaded, not the one in the app
    bool askedList = false, reportList = false;     // the user asked: say how it went
    ListUpdate::Outcome listOutcome = ListUpdate::Outcome::Current;
    Failure listFailure = Failure::None;
    double lookAgain = 0, deafUntil = 0;            // deaf: a message has just opened by itself, so a press was not meant for it
    bool tellingApp = false;

    const char* t(const Text& w) const { return w.in[lang]; }
    void touch() { dirty[0] = dirty[1] = true; }
    void applyLanguage();
    void rescan(Catalog* next = nullptr);           // next: takes the place of the list in use
    bool refreshCards();                // true: another card is in, the lists were read again
    void cleanCards();
    void removeOldName();
    void loadList();
    void lookForList();
    void finishList();                  // only while no menu or download holds on to a game
    bool quiet() const { return !download && menus.empty() && !searching && !credits; }
    bool newerApp() const;
    void tellNewApp();
    void closeMenu();                   // by the user
    std::string listFolder() const { return paths.state + "/list"; }
    std::string gamePicture(const std::string& name) const;
    void refilter(const std::string& keep = {});
    void saveSettings();
    const Game* selected() const;
    int rows(Scene s) const;
    bool listing() const { return scene == Discover || scene == Ports; }
    void move(int by);
    void open(Menu m);
    void message(const std::string& title, const std::string& note, const std::string& art);
    void change(Scene s);
    void activate();
    void filterMenu();
    void startMenu();
    void gameMenu(const Game& g);
    void fileMenu(const LocalFile& f);
    void settingMenu(int row);
    void get(const Game& g);            // ports first say what else they need
    std::string needs(const Game& g) const;
    void chooseCard(const Game& g);
    void begin(const Game& g, const Card& card);
    void finish();
    void confirmRemove(const LocalFile& f);
    Option peelOption();
    void typeKey(const std::string& key);
    void handle(Button b);
    struct Look {                       // what a press can change: where the cursor is, and what is open
        std::vector<int> place;
        std::vector<long> open;
    };
    Look look() const;
    void react(const Look& before, Button b);      // b None: a tap
    std::string cardName(int number) const;
    std::string cardSpace(const Card& card) const;

    void drawTop();
    void drawHeader();
    void drawGame(const Game& g, const LocalFile* f);
    void drawFile(const LocalFile& f);
    void drawAbout();
    void drawMatches();
    void drawBottom();
    void drawTabs();
    void drawDiscover();
    void drawLibrary();
    void drawSettings();
    void drawMenu(Menu& m);
    void drawKeyboard();
    void drawCredits();
    void drawProgress();
    void drawEmpty(const Text& title, const Text& hint, const char* art);
    void drawPosition(int count);
    void row(int index, int y, int height, bool on, std::function<void()> run);
    void chip(int right, int y, const std::string& label, uint32_t ink, uint32_t paper);
    std::pair<const Text*, uint32_t> state(const Game& g, const LocalFile* f) const;
    void hints(const std::vector<std::tuple<const char*, std::string, std::function<void()>>>& list);
    void hit(int x, int y, int w, int h, std::function<void()> run) { hits.push_back({x, y, w, h, std::move(run)}); }
    std::string art(const char* name) const { return paths.assets + "/images/" + name + ".png"; }
    bool gameIcon(int s, const Game& g, int x, int y, int side);
};

std::string sizeText(int64_t bytes);
