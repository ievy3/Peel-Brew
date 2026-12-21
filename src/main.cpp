// SPDX-License-Identifier: MIT
// Start-up, the event loop and the way out. One process; nothing stays behind when it ends.
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/eventfd.h>
#include <sys/signalfd.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <sstream>
#include <stdexcept>
#include "ui/app.h"
#include "version.h"
#ifdef PEEL_BREW_DEVICE
#include "src/input.h"
#include "src/kms.h"
#endif

static double seconds() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return double(t.tv_sec) + double(t.tv_nsec) / 1e9;
}

static Button named(const std::string& s) {
    static const char* names[] = {"", "UP", "DOWN", "LEFT", "RIGHT", "A", "B", "X", "Y", "L", "R", "START"};
    for (int i = 1; i < 12; ++i) if (s == names[i]) return Button(i);
    return Button::None;
}

// Test commands, one per line: KEY name, TAP x y, SCROLL n, SHOT prefix, WAIT ms, WAITDONE, WAITLIST, QUIT, and on the PC SOUNDS. On the device they come
// from the FIFO named in PEEL_BREW_CTL, which nothing sets in normal use; they reach this app only, never the menu.
class Commands {
    int fd;
    std::string pending;
    std::deque<std::string> queue;
    double until = 0;
    bool waitDone = false, waitList = false;
public:
    explicit Commands(int f) : fd(f) {}
    int pollFd() const { return fd; }
    bool waiting() const { return !queue.empty(); }
    void read() {
        char b[1024];
        const ssize_t n = ::read(fd, b, sizeof b);
        if (n <= 0) { if (n == 0 || errno != EAGAIN) fd = -1; return; }
        pending.append(b, size_t(n));
        for (size_t at; (at = pending.find('\n')) != std::string::npos; pending.erase(0, at + 1)) queue.push_back(pending.substr(0, at));
    }
    bool ended() const { return fd < 0 && queue.empty(); }
    void run(App& app, Canvas& canvas, double now) {
        while (!queue.empty() && !app.quit) {
            if (now < until || (waitDone && app.busy()) || (waitList && app.checking())) return;
            waitDone = waitList = false;
            std::istringstream in(queue.front());
            queue.pop_front();
            std::string what, arg;
            in >> what;
            if (what == "KEY") { in >> arg; app.press(named(arg)); }
            else if (what == "TAP") { int x = -1, y = -1; in >> x >> y; app.draw(); app.tap(x, y); app.dirty[0] = app.dirty[1] = true; }
            else if (what == "SCROLL") { int n = 0; in >> n; app.scroll(n); }
            else if (what == "SHOT") {
                in >> arg;
                app.dirty[0] = app.dirty[1] = true;
                app.draw();
                app.dirty[0] = app.dirty[1] = true;         // still to be shown on the panels
                if (!canvas.save(0, arg + "-top.png") || !canvas.save(1, arg + "-bottom.png")) fprintf(stderr, "SHOT failed: %s\n", arg.c_str());
            }
            else if (what == "WAIT") { int ms = 0; in >> ms; until = now + ms / 1000.0; }
            else if (what == "WAITDONE") waitDone = true;
            else if (what == "WAITLIST") waitList = true;
            else if (what == "QUIT") app.quit = true;
#ifndef PEEL_BREW_DEVICE
            else if (what == "SOUNDS") {        // the cues so far, for the tests
                static const char* names[] = {"none", "move", "select", "back", "done", "refused"};
                std::string list;
                for (Cue c : app.sounds()) list += std::string(list.empty() ? "" : " ") + names[int(c)];
                fprintf(stderr, "SOUNDS %s\n", list.c_str());
            }
#endif
        }
    }
};

static int run(int argc, char** argv) {
    Paths paths;
    int width = 1024, height = 768;
    (void)argc; (void)argv; (void)width; (void)height;
#ifdef PEEL_BREW_TEST
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string k = argv[i], v = argv[i + 1];
        if (k == "--size") sscanf(v.c_str(), "%dx%d", &width, &height);
        else if (k == "--assets") paths.assets = v;
        else if (k == "--state") paths.state = v;
        else if (k == "--root") paths.root = v;
        else if (k == "--system") paths.systemConf = v;
        else if (k == "--peel") paths.peelTile = v;
        else if (k == "--peel-settings") paths.peelConf = v;
    }
#endif
    if (mkdir(paths.state.c_str(), 0755) && errno != EEXIST) fprintf(stderr, "State folder: %s\n", strerror(errno));

    sigset_t set;
    sigemptyset(&set);
    for (int s : {SIGTERM, SIGINT, SIGHUP, SIGCONT}) sigaddset(&set, s);
    sigprocmask(SIG_BLOCK, &set, nullptr);              // before any thread starts, so they all inherit it
    signal(SIGPIPE, SIG_IGN);
    Fd signals(signalfd(-1, &set, SFD_CLOEXEC | SFD_NONBLOCK)), wake(eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK));
    if (!signals || !wake) throw std::runtime_error("signalfd or eventfd unavailable");

#ifdef PEEL_BREW_DEVICE
    auto env = [](const char* name, const char* other) { const char* v = getenv(name); return std::string(v && *v ? v : other); };
    banana::Display display;
    std::string error;
    for (int i = 0; !display.open(env("BANANA_TOP", "DSI-2"), error); ++i) {
        if (i == 4) throw std::runtime_error("display: " + error);
        usleep(250000);                                 // the menu may still be letting go of it
    }
    width = display.width(); height = display.height();
    banana::Input input;
    auto openInput = [&] { input.open(env("BANANA_TOUCH", "fe5e0000.i2c"), width, height); };
    openInput();
    int ctl = -1;
    if (const char* f = getenv("PEEL_BREW_CTL")) ctl = open(f, O_RDWR | O_NONBLOCK | O_CLOEXEC);
#else
    const int ctl = 0;
#endif
    Canvas canvas(width, height, paths.assets);
    App app(canvas, paths, wake.get());
    Commands commands(ctl);
    const double started = seconds();
    bool firstFrame = true;

#ifdef PEEL_BREW_DEVICE
    Button held = Button::None;                         // direction keys repeat while held
    double repeatAt = 0, showAt = 0;
    float downX = 0, downY = 0;
    bool touching = false, dragged = false, unshown = false;
    const uint32_t* screens[2] = {canvas.screen[0].data(), canvas.screen[1].data()};
    banana::Damage damage[2];
#endif
    while (!app.quit) {
        double now = seconds();
        app.tick(now);
        commands.run(app, canvas, now);
        if (app.quit) break;
#ifdef PEEL_BREW_DEVICE
        if (held != Button::None && now >= repeatAt) { app.press(held); repeatAt = now + 0.09; }
        const bool tooSoon = unshown && now < showAt;
        if ((app.dirty[0] || app.dirty[1]) && !display.flipPending() && !tooSoon) {
            showAt = now + 0.1;
            for (int s = 0; s < 2; ++s) if (app.dirty[s]) damage[s] = {0, 0, width, height};
            app.draw();
            const auto failed = display.failedSets;
            display.present(screens, damage);
            damage[0] = damage[1] = {};
            unshown = display.failedSets != failed;             // another program still has the panels: show it again soon
            if (unshown) app.dirty[0] = app.dirty[1] = true;
            if (firstFrame) { fprintf(stderr, "First frame after %.0f ms\n", (seconds() - started) * 1000); firstFrame = false; }
        }
#else
        if (app.dirty[0] || app.dirty[1]) app.draw();
        if (commands.ended() && !app.busy()) break;
        (void)firstFrame; (void)started;
#endif
        std::vector<pollfd> p{{signals.get(), POLLIN, 0}, {wake.get(), POLLIN, 0}, {commands.pollFd(), POLLIN, 0}};
        double wait = app.nextTick(seconds());
        if (commands.waiting()) wait = std::min(wait, 0.02);
#ifdef PEEL_BREW_DEVICE
        if (held != Button::None) wait = std::min(wait, std::max(0.0, repeatAt - seconds()));
        if (unshown) wait = 0.1;
        p.push_back({display.pollFd(), POLLIN, 0});
        int fds[32];
        const int n = input.fds(fds, 32);
        for (int i = 0; i < n; ++i) p.push_back({fds[i], POLLIN, 0});
#endif
        if (poll(p.data(), p.size(), int(std::ceil(wait * 1000))) < 0 && errno != EINTR) throw std::runtime_error("poll failed");
        bool awake = false;
        if (p[0].revents) {
            signalfd_siginfo s;
            while (read(signals.get(), &s, sizeof s) == ssize_t(sizeof s)) {
                if (s.ssi_signo == SIGCONT) awake = true;
                else { fprintf(stderr, "Stopping on signal %u\n", s.ssi_signo); app.quit = true; }
            }
        }
        if (awake) {
            app.resumed();
#ifdef PEEL_BREW_DEVICE
            // Buttons pressed while we slept were not meant for us: open the devices again and drop what they queued.
            held = Button::None;
            touching = false;
            openInput();
            continue;
#endif
        }
        if (p[1].revents) { uint64_t count; if (read(wake.get(), &count, sizeof count) < 0) {} }
        if (p[2].revents) commands.read();
#ifdef PEEL_BREW_DEVICE
        if (p[3].revents & POLLIN) display.handleEvents();
        for (int i = 0; i < n; ++i) {
            if (!p[size_t(4 + i)].revents) continue;
            input.read(fds[i], [&](const banana::InputEvent& e) {
                using K = banana::Key;
                using E = banana::InputEvent;
                if (app.quit) return;
                if (e.type == E::PRESS || e.type == E::RELEASE) {
                    const Button b = e.key == K::UP ? Button::Up : e.key == K::DOWN ? Button::Down : e.key == K::LEFT ? Button::Left :
                        e.key == K::RIGHT ? Button::Right : e.key == K::A ? Button::A : e.key == K::B ? Button::B : e.key == K::X ? Button::X :
                        e.key == K::Y ? Button::Y : e.key == K::L ? Button::L : e.key == K::R ? Button::R : e.key == K::START ? Button::Start : Button::None;
                    if (e.type == E::RELEASE) { if (b == held) held = Button::None; return; }
                    if (b == Button::None) return;
                    held = b >= Button::Up && b <= Button::Right ? b : Button::None;
                    repeatAt = seconds() + 0.4;
                    app.press(b);
                }
                else if (e.screen == 1) {
                    const float x = e.x / canvas.scale, y = e.y / canvas.scale;
                    if (e.type == E::TOUCH_DOWN) { downX = x; downY = y; touching = true; dragged = false; }
                    if (!touching) return;
                    if (e.type == E::TOUCH_MOVE) {
                        const int rows = int((downY - y) / 58);
                        if (rows) { app.scroll(rows); downY -= float(rows * 58); dragged = true; }
                    }
                    if (e.type == E::TOUCH_UP) {
                        touching = false;
                        if (!dragged && std::fabs(x - downX) < 20 && std::fabs(y - downY) < 20) app.tap(int(downX), int(downY));
                    }
                }
            });
        }
        if (input.rescanDue()) { held = Button::None; openInput(); }
#endif
    }
#ifdef PEEL_BREW_DEVICE
    if (ctl >= 0) close(ctl);
    if (app.openPeel) {
        // Hand over to Peel's own menu entry, exactly as the BananaOS menu starts it.
        app.stopChecking();
        display.close();
        input.close();
        sigprocmask(SIG_UNBLOCK, &set, nullptr);
        signal(SIGPIPE, SIG_DFL);
        execl("/bin/bash", "bash", paths.peelTile.c_str(), static_cast<char*>(nullptr));
        throw std::runtime_error("Peel 3DS could not be opened");
    }
#else
    if (app.openPeel) fprintf(stderr, "OPEN PEEL\n");
    if (Canvas::overflows) { fprintf(stderr, "%d labels do not fit\n", Canvas::overflows); return 3; }
#endif
    return 0;
}

int main(int argc, char** argv) {
    fprintf(stderr, "Peel Brew 3DS %s\n", PEEL_BREW_VERSION);
    try { return run(argc, argv); }
    catch (const std::exception& e) { fprintf(stderr, "Peel Brew 3DS stopped: %s\n", e.what()); return 1; }
}
