// SPDX-License-Identifier: GPL-3.0-or-later
// One download: a hidden .part file, streamed and hashed, checked, then renamed into place.
#pragma once
#include <atomic>
#include <cstdint>
#include <string>
#include <thread>
#include "../database/catalog.h"
#include "../storage/storage.h"

enum class Failure {
    None, Cancelled, Offline, Timeout, Certificate, Server, Address, Space, CardGone, CardWrite, NameTaken, Damaged
};
const char* failureName(Failure f);         // for the log

class Download {
    const Storage& storage;
    const Game game;                        // copies: the lists may be reloaded meanwhile
    const Card card;
    const int wake;
    std::atomic<bool> stop{false}, finished{false}, checking{false};
    std::atomic<int64_t> got{0};
    std::atomic<int> tries{0};
    Failure failure = Failure::None;        // valid once finished
    std::string detail;
    std::thread worker;                     // last: it uses all of the above

    Failure run();
    Failure fetch(int file);
public:
    Download(const Storage& storage, const Game& game, const Card& card, int wakeFd);   // wakeFd: an eventfd
    ~Download();                            // cancels and waits
    void cancel() { stop = true; }
    bool done() const { return finished; }
    Failure result() const { return failure; }
    int64_t bytes() const { return got; }
    int attempt() const { return tries; }
    bool verifying() const { return checking; }
    const Game& item() const { return game; }
    const Card& target() const { return card; }
};
