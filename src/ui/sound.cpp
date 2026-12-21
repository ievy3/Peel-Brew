// SPDX-License-Identifier: MIT
#include "sound.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <type_traits>
#ifdef PEEL_BREW_DEVICE
#include <dlfcn.h>
#include <sys/stat.h>
#include <cerrno>
#endif

// Each cue is one or two soft notes with a quick start and a damped overtone, at the pitches Peel 3DS uses.
std::vector<int16_t> Sound::tone(Cue cue, int volume) {
    std::vector<int16_t> out;
    const double scale = std::clamp(volume, 0, 100) / 100.0 * 0.9;        // headroom on the handheld's speaker
    auto note = [&](int startMs, int lengthMs, double hz, double level) {
        const size_t first = size_t(startMs) * 48, n = size_t(lengthMs) * 48;
        if (out.size() < first + n) out.resize(first + n);
        for (size_t i = 0; i < n; ++i) {
            const double t = double(i) / 48000, u = double(i) / double(n - 1);
            const double rise = t < 0.004 ? 0.5 - 0.5 * std::cos(3.141592653589793 * t / 0.004) : 1;
            const double fall = std::pow(1 - u, 2.2), phase = 6.283185307179586 * hz * t;
            const double value = rise * fall * (std::sin(phase) + 0.3 * std::exp(-5 * u) * std::sin(2 * phase));
            const long sum = long(out[first + i]) + std::lround(level * scale * value);
            out[first + i] = int16_t(std::clamp(sum, -32767L, 32767L));
        }
    };
    switch (cue) {
    case Cue::Move: note(0, 60, 1174.66, 12000); break;
    case Cue::Select: note(0, 86, 783.99, 20000); note(46, 109, 1318.51, 18500); break;
    case Cue::Back: note(0, 72, 1318.51, 19000); note(39, 96, 739.99, 18500); break;
    case Cue::Done: note(0, 54, 880.00, 18000); note(33, 75, 1396.91, 17000); break;
    case Cue::Refused: note(0, 69, 493.88, 11000); note(41, 71, 415.30, 10500); break;
    case Cue::None: return out;
    }
    out.resize(out.size() + 30 * 48);     // silence to end on, so that ALSA running dry later makes no click
    return out;
}

#ifndef PEEL_BREW_DEVICE

Sound::Sound(int v) : volume(v) {}
Sound::~Sound() {}
void Sound::play(Cue cue) { if (cue != Cue::None && volume > 0) played.push_back(cue); }
void Sound::stop() {}

#else

namespace {
// libasound is opened when the store starts, not linked: without it the store still runs, only silent.
struct Alsa {
    using Pcm = void;
    int (*open)(Pcm**, const char*, int, int) = nullptr;
    int (*setParams)(Pcm*, int, int, unsigned, unsigned, int, unsigned) = nullptr;
    long (*writei)(Pcm*, const void*, unsigned long) = nullptr;
    int (*recover)(Pcm*, int, int) = nullptr;
    int (*drop)(Pcm*) = nullptr;
    int (*delay)(Pcm*, long*) = nullptr;
    int (*close)(Pcm*) = nullptr;
    int (*freeConfig)() = nullptr;
    bool load() {
        void* lib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!lib) return false;
        auto get = [lib](auto& f, const char* name) { f = reinterpret_cast<std::remove_reference_t<decltype(f)>>(dlsym(lib, name)); return f != nullptr; };
        return get(open, "snd_pcm_open") && get(setParams, "snd_pcm_set_params") && get(writei, "snd_pcm_writei") &&
            get(recover, "snd_pcm_recover") && get(drop, "snd_pcm_drop") && get(delay, "snd_pcm_delay") && get(close, "snd_pcm_close") &&
            get(freeConfig, "snd_config_update_free_global");
    }
};
constexpr int PLAYBACK = 0, NONBLOCK = 1, S16_LE = 2, INTERLEAVED = 3;

// BananaOS rewrites this file when the output changes, for example when headphones go in.
long long route() {
    struct stat s{};
    if (stat("/run/banana/asound.conf", &s)) return 0;
    return s.st_mtim.tv_sec * 1000000000LL + s.st_mtim.tv_nsec + (long long)s.st_ino;
}
}

Sound::Sound(int v) : volume(v) {
    if (volume <= 0) return;
    try { worker = std::thread([this] { try { run(); } catch (const std::exception&) {} }); }
    catch (const std::exception&) {}        // no thread: no sound
}

Sound::~Sound() { stop(); }

void Sound::play(Cue cue) {
    if (cue == Cue::None || !worker.joinable()) return;
    {
        std::lock_guard<std::mutex> l(lock);
        pending = cue;
    }
    wake.notify_one();
}

void Sound::stop() {
    {
        std::lock_guard<std::mutex> l(lock);
        ending = true;
    }
    wake.notify_one();
    if (worker.joinable()) worker.join();
}

void Sound::run() {
    using Clock = std::chrono::steady_clock;
    Alsa a;
    if (!a.load()) { fprintf(stderr, "Menu sounds: no libasound\n"); return; }
    std::vector<int16_t> tones[6];
    for (int i = 1; i < 6; ++i) tones[i] = tone(Cue(i), volume);
    void* pcm = nullptr;
    long long where = route();
    const std::vector<int16_t>* now = nullptr;
    size_t at = 0;
    constexpr size_t BLOCK = 240, FADE = 96;     // 5 ms blocks; 2 ms from one tone into the next
    int16_t before[FADE];
    bool fading = false;
    Clock::time_point endBy{};
    auto shut = [&] { if (pcm) { a.drop(pcm); a.close(pcm); pcm = nullptr; } };

    for (;;) {
        const bool sounding = now && at < now->size();
        Cue next;
        bool end;
        {
            std::unique_lock<std::mutex> l(lock);
            auto ready = [this] { return ending || pending != Cue::None; };
            // Idle: wait for a cue. After 20 quiet seconds the output is let go of.
            if (!sounding && !ready()) {
                if (!pcm) wake.wait(l, ready);
                else if (!wake.wait_for(l, std::chrono::seconds(20), ready)) { l.unlock(); shut(); continue; }
            }
            next = pending;
            pending = Cue::None;
            end = ending;
        }
        if (end) {
            if (endBy == Clock::time_point{}) endBy = Clock::now() + std::chrono::milliseconds(300);
            if (!sounding || Clock::now() > endBy) break;
            next = Cue::None;               // only the tone already started
        }
        if (next != Cue::None) {
            if (const auto r = route(); r != where) { shut(); a.freeConfig(); where = r; }
            if (!pcm) {
                // Could not open: the tone that was playing is lost as well, so nothing keeps the loop from waiting.
                if (a.open(&pcm, "default", PLAYBACK, NONBLOCK) < 0) { pcm = nullptr; now = nullptr; continue; }
                if (a.setParams(pcm, S16_LE, INTERLEAVED, 2, 48000, 1, 25000) < 0) { shut(); now = nullptr; continue; }
            }
            fading = sounding;
            if (fading) for (size_t i = 0; i < FADE; ++i) before[i] = at + i < now->size() ? (*now)[at + i] : 0;
            now = &tones[int(next)];
            at = 0;
        }
        if (!pcm) now = nullptr;            // never write without an output
        if (!now || at >= now->size()) continue;
        int16_t block[BLOCK * 2];
        const size_t n = std::min(BLOCK, now->size() - at);
        for (size_t i = 0; i < n; ++i) {
            int s = (*now)[at + i];
            if (fading && at + i < FADE) s = (s * int(at + i) + before[at + i] * int(FADE - at - i)) / int(FADE);
            block[2 * i] = block[2 * i + 1] = int16_t(s);
        }
        const long wrote = a.writei(pcm, block, n);
        if (wrote > 0) at += size_t(wrote);
        else if (wrote == -EAGAIN || wrote == 0) std::this_thread::sleep_for(std::chrono::milliseconds(3));
        else if (a.recover(pcm, int(wrote), 1) < 0) { shut(); now = nullptr; }
        if (at >= FADE) fading = false;
    }
    // Let what ALSA still holds be heard before letting go: dropping it would cut the tone short.
    long queued = 0;
    if (pcm && a.delay(pcm, &queued) == 0 && queued > 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(std::min(150L, queued * 1000 / 48000 + 1)));
    shut();
}

#endif
