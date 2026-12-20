// SPDX-License-Identifier: MIT
// Looks for a newer list of games on the project page while the store is open. The list and its pictures are checked
// before they replace anything, and the list that came with the app stays as it is.
#pragma once
#include <atomic>
#include <string>
#include <thread>
#include "catalog.h"
#include "../download/download.h"

class ListUpdate {
public:
    // Pictures: the list is the same, but pictures missing last time have arrived.
    enum class Outcome { Current, Updated, Pictures, Failed };
    // bundled: the pictures that came with the app. folder: where a downloaded list lives. revision: of the list in use.
    ListUpdate(std::string address, std::string bundled, std::string folder, int64_t revision, int wakeFd);
    ~ListUpdate();                          // cancels and waits
    bool done() const { return finished; }
    Outcome result() const { return outcome; }
    Failure reason() const { return why; }  // after Failed
    Catalog fresh;                          // after Updated; the caller may take it

    static std::string address();           // empty: do not look
private:
    const std::string base, bundled, folder;
    const int64_t revision;
    const int wake;
    std::atomic<bool> stop{false}, finished{false};
    Outcome outcome = Outcome::Failed;
    Failure why = Failure::Server;
    std::string detail;
    std::thread worker;                     // last: it uses all of the above

    Outcome run();
};
