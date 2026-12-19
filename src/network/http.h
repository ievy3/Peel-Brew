// SPDX-License-Identifier: GPL-3.0-or-later
// One HTTPS request at a time, with certificate checks and every redirect checked against the reviewed hosts.
#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

// Sink: one of the caller's own functions stopped the transfer.
enum class NetResult { Ok, Cancelled, Offline, Timeout, Certificate, Refused, Status, Sink };

struct NetReply {
    NetResult result = NetResult::Offline;
    long status = 0;
    std::string detail;             // for the log only
};

class Http {
    void* curl = nullptr;
public:
    using Begin = std::function<bool(int64_t length, bool partial)>;    // before the first byte; length -1: not told
    using Sink = std::function<bool(const char*, size_t)>;
    Http();
    ~Http();
    Http(const Http&) = delete;
    Http& operator=(const Http&) = delete;
    NetReply get(const std::string& url, int64_t from, const std::atomic<bool>& cancel, const Begin& begin, const Sink& sink);
};

bool networkUp();                   // an interface other than loopback has an address
