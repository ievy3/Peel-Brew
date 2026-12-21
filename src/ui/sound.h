// SPDX-License-Identifier: MIT
// Short menu tones, made while the store runs: no sound files. On the device they go to ALSA's "default" output,
// which BananaOS points at the speaker or the headphones. Without ALSA the store stays silent.
#pragma once
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

enum class Cue { None, Move, Select, Back, Done, Refused };

class Sound {
public:
    explicit Sound(int volume);         // 0 to 100; 0 never opens the output
    ~Sound();                           // lets the tone that is playing end, for a short while (stop() does the same)
    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;
    void play(Cue cue);
    void stop();                        // before another program takes the output over: ends the tone first, as the destructor
    static std::vector<int16_t> tone(Cue cue, int volume);     // mono, 48 kHz
#ifndef PEEL_BREW_DEVICE
    std::vector<Cue> played;            // tests read what would have sounded
#endif

private:
    const int volume;
#ifdef PEEL_BREW_DEVICE
    std::mutex lock;
    std::condition_variable wake;
    Cue pending = Cue::None;
    bool ending = false;
    std::thread worker;
    void run();
#endif
};
