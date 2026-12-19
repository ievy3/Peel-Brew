// SPDX-License-Identifier: GPL-3.0-or-later
// Two software-drawn screens. Everything is placed on a 640x480 grid and scaled to the panel (1.0 on the RG DS,
// 1.6 on the RG DS Plus). Text and image scaling come from BananaOS's rnds rasteriser.
#pragma once
#include <cstdint>
#include <list>
#include <memory>
#include <string>
#include <vector>
#include "rnds/RndsRaster.h"

// ink is the screen's ground and what is written on a strong fill; paper, muted and the accents are read on ink, card, raised and roast.
namespace color {
extern uint32_t ink, card, raised, line, paper, muted, orange, roast, cream, good, fair, bad;
void theme(bool light);
}

// Decoded and scaled pictures, least recently used ones dropped first.
class ImageCache {
    struct Entry { std::string key; std::shared_ptr<const rnds::Bitmap> image; size_t bytes; };
    std::list<Entry> entries;
    size_t total = 0, limit;
public:
    explicit ImageCache(size_t bytes) : limit(bytes) {}
    // Fitted into w x h panel pixels. pixelArt: whole multiples only, never smoothed. Null when unreadable.
    std::shared_ptr<const rnds::Bitmap> get(const std::string& path, int w, int h, bool pixelArt);
    void setLimit(size_t bytes);
    void clear();
    size_t used() const { return total; }
};

class Canvas {
    std::shared_ptr<rnds::Font> font, latin, korean;
    bool fallback = false;
    std::string assets;
    rnds::TextLine fit(const std::string& s, int& size, int width, bool& cut);
    void needGlyphs(const std::u32string& s);
public:
    const int w, h;
    const float scale;
    std::vector<uint32_t> screen[2];        // 0 top, 1 bottom
    ImageCache images{8u << 20};

    Canvas(int width, int height, std::string assetFolder);
    void setKorean(bool on);
    int px(int units) const { return int(units * scale + .5f); }
    void clear(int s);
    void box(int s, int x, int y, int width, int height, int radius, uint32_t c);
    void frame(int s, int x, int y, int width, int height, int radius, int thick, uint32_t c, uint32_t inside);
    // align 0 left, 1 centre, 2 right. label() is for our own words, which must fit; text() may end in an ellipsis.
    void text(int s, const std::string& t, int x, int y, int size, uint32_t c, int width, int align = 0);
    void label(int s, const std::string& t, int x, int y, int size, uint32_t c, int width, int align = 0);
    int measure(const std::string& t, int size);    // in grid units, rounded up
    // Wrapped text; returns how many lines were used.
    int paragraph(int s, const std::string& t, int x, int y, int size, int leading, uint32_t c, int width, int maxLines, int align = 0);
    std::vector<std::string> wrap(const std::string& t, int size, int width, int maxLines = 0);
    // Centred in the given area; false when there is no such picture.
    bool picture(int s, const std::string& path, int x, int y, int width, int height, bool pixelArt);
    bool save(int s, const std::string& path) const;
    static int overflows;                   // labels that did not fit, counted for the tests
private:
    int lift(int size) const;
    void draw(int s, const rnds::Bitmap& b, int left, int top, uint32_t tint);
};
