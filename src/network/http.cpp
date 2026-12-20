// SPDX-License-Identifier: MIT
#include "http.h"
#include <curl/curl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <cstdlib>
#include <stdexcept>
#include "../database/catalog.h"
#include "../version.h"

Http::Http() {
    static const CURLcode ready = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (ready || !(curl = curl_easy_init())) throw std::runtime_error("libcurl unavailable");
}
Http::~Http() { curl_easy_cleanup(static_cast<CURL*>(curl)); }

namespace {
struct Transfer {
    CURL* curl;
    const std::atomic<bool>& cancel;
    const Http::Begin& begin;
    const Http::Sink& sink;
    bool started = false, stopped = false;
};

size_t body(char* data, size_t one, size_t count, void* p) {
    auto& t = *static_cast<Transfer*>(p);
    const size_t n = one * count;
    long status = 0;
    curl_easy_getinfo(t.curl, CURLINFO_RESPONSE_CODE, &status);
    if (status != 200 && status != 206) return n;               // an error page or a redirect's text: not the file
    if (!t.started) {
        curl_off_t length = -1;
        curl_easy_getinfo(t.curl, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &length);
        t.started = true;
        t.stopped = !t.begin(length, status == 206);
    }
    if (!t.stopped) t.stopped = !t.sink(data, n);
    return t.stopped ? 0 : n;
}

int progress(void* p, curl_off_t, curl_off_t, curl_off_t, curl_off_t) { return static_cast<Transfer*>(p)->cancel ? 1 : 0; }
}

NetReply Http::get(const std::string& first, int64_t from, const std::atomic<bool>& cancel, const Begin& begin, const Sink& sink) {
    auto c = static_cast<CURL*>(curl);
    NetReply r;
    std::string url = first;
    for (int hop = 0; hop < 6; ++hop) {
        if (!allowedUrl(url, hop > 0) && !(hop == 0 && listUrl(url))) { r.result = NetResult::Refused; r.detail = "address not allowed"; return r; }
        Transfer t{c, cancel, begin, sink};
        char error[CURL_ERROR_SIZE] = "";
        CURLcode set = CURLE_OK;
        auto option = [&](CURLoption o, auto v) { if (!set) set = curl_easy_setopt(c, o, v); };
        curl_easy_reset(c);
        option(CURLOPT_URL, url.c_str());
        option(CURLOPT_PROTOCOLS_STR, "https");
        option(CURLOPT_FOLLOWLOCATION, 0L);                     // followed below, after a check of the address
        option(CURLOPT_SSL_VERIFYPEER, 1L);
        option(CURLOPT_SSL_VERIFYHOST, 2L);
        option(CURLOPT_SSLVERSION, long(CURL_SSLVERSION_TLSv1_2));
        option(CURLOPT_PROXY, "");
        option(CURLOPT_USERAGENT, "Peel-Brew-3DS/" PEEL_BREW_VERSION);
        option(CURLOPT_CONNECTTIMEOUT, 15L);
        option(CURLOPT_LOW_SPEED_LIMIT, 64L);
        option(CURLOPT_LOW_SPEED_TIME, 20L);
        option(CURLOPT_NOSIGNAL, 1L);
        option(CURLOPT_BUFFERSIZE, 64L * 1024);
        option(CURLOPT_ERRORBUFFER, error);
        option(CURLOPT_WRITEFUNCTION, body);
        option(CURLOPT_WRITEDATA, &t);
        option(CURLOPT_XFERINFOFUNCTION, progress);
        option(CURLOPT_XFERINFODATA, &t);
        option(CURLOPT_NOPROGRESS, 0L);
        option(CURLOPT_RESUME_FROM_LARGE, curl_off_t(from));
#ifdef PEEL_BREW_TEST
        if (const char* ca = getenv("PEEL_BREW_TEST_CA")) option(CURLOPT_CAINFO, ca);
#endif
        // Cancelling must not wait for a name lookup that hangs. An older libcurl without the option still works.
        curl_easy_setopt(c, CURLOPT_QUICK_EXIT, 1L);
        if (set) { r.result = NetResult::Refused; r.detail = curl_easy_strerror(set); return r; }
        const CURLcode code = curl_easy_perform(c);
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &r.status);
        r.detail = *error ? error : code ? curl_easy_strerror(code) : "HTTP " + std::to_string(r.status);
        if (cancel) { r.result = NetResult::Cancelled; return r; }
        if (t.stopped) { r.result = NetResult::Sink; return r; }
        switch (code) {
        case CURLE_OK: break;
        case CURLE_PEER_FAILED_VERIFICATION: case CURLE_SSL_CACERT_BADFILE: case CURLE_SSL_ISSUER_ERROR:
            r.result = NetResult::Certificate; return r;
        case CURLE_OPERATION_TIMEDOUT: r.result = NetResult::Timeout; return r;
        case CURLE_RANGE_ERROR: r.status = 416; r.result = NetResult::Status; return r;
        default: r.result = NetResult::Offline; return r;
        }
        if (r.status == 200 || r.status == 206) { r.result = NetResult::Ok; return r; }
        char* next = nullptr;
        curl_easy_getinfo(c, CURLINFO_REDIRECT_URL, &next);
        if (r.status < 300 || r.status > 399 || !next) { r.result = NetResult::Status; return r; }
        url = next;
    }
    r.result = NetResult::Refused;
    r.detail = "too many redirects";
    return r;
}

bool networkUp() {
#ifdef PEEL_BREW_TEST
    return !getenv("PEEL_BREW_TEST_OFFLINE");
#endif
    ifaddrs* all = nullptr;
    if (getifaddrs(&all)) return true;
    bool up = false;
    for (auto i = all; i; i = i->ifa_next) {
        if (!i->ifa_addr || (i->ifa_flags & IFF_LOOPBACK) || !(i->ifa_flags & IFF_RUNNING)) continue;
        if (i->ifa_addr->sa_family == AF_INET) up = true;
        if (i->ifa_addr->sa_family == AF_INET6 && !IN6_IS_ADDR_LINKLOCAL(&reinterpret_cast<sockaddr_in6*>(i->ifa_addr)->sin6_addr)) up = true;
    }
    freeifaddrs(all);
    return up;
}
