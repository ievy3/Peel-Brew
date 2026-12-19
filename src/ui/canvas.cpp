// SPDX-License-Identifier: GPL-3.0-or-later
#include "canvas.h"
#include <png.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace color {
uint32_t ink, card, raised, line, paper, muted, orange, roast, cream, good, fair, bad;
void theme(bool light) {
    static const uint32_t sets[2][12] = {
        {0x121215, 0x24252d, 0x30313a, 0x41434d, 0xf9f5ec, 0xb5b4bd, 0xffa334, 0x3c2c21, 0xf3dfc1, 0x79dfc2, 0xffc44d, 0xff8270},
        {0xf7f0e4, 0xfffdf8, 0xebe1d1, 0xd2c5b2, 0x2b1a12, 0x62564c, 0xa84400, 0xffe3c0, 0x6b4423, 0x0b674f, 0x7d5200, 0xb0241c}};
    int i = 0;
    for (uint32_t* c : {&ink, &card, &raised, &line, &paper, &muted, &orange, &roast, &cream, &good, &fair, &bad}) *c = sets[light][i++];
}
}

int Canvas::overflows = 0;
constexpr unsigned MAX_SIDE = 1024;

static std::string systemFont(const char* name) {
#ifdef PEEL_BREW_TEST
    if (const char* folder = getenv("PEEL_BREW_TEST_FONTS")) return std::string(folder) + "/" + name;
#endif
    return std::string("/usr/share/banana/") + name;
}

static rnds::Bitmap readPng(const std::string& path) {
    rnds::Bitmap b;
    png_image im;
    memset(&im, 0, sizeof im);
    im.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&im, path.c_str())) return b;
    if (im.width <= MAX_SIDE && im.height <= MAX_SIDE) {
        im.format = PNG_FORMAT_RGBA;
        b.px.resize(PNG_IMAGE_SIZE(im));
        if (png_image_finish_read(&im, nullptr, b.px.data(), 0, nullptr)) { b.w = int(im.width); b.h = int(im.height); }
        else b.px.clear();
    }
    png_image_free(&im);
    return b;
}

std::shared_ptr<const rnds::Bitmap> ImageCache::get(const std::string& path, int w, int h, bool pixelArt) {
    if (path.empty()) return nullptr;
    const auto key = path + '|' + std::to_string(w) + 'x' + std::to_string(h);
    for (auto it = entries.begin(); it != entries.end(); ++it)
        if (it->key == key) { entries.splice(entries.begin(), entries, it); return entries.front().image; }
    auto b = readPng(path);
    if (!b.empty()) {
        if (pixelArt) {
            const int n = std::max(1, std::min(w / b.w, h / b.h));
            if (n > 1) b = rnds::resizeNearest(b, b.w * n, b.h * n);
        } else {
            const float f = std::min(float(w) / b.w, float(h) / b.h);
            const int tw = std::max(1, int(b.w * f + .5f)), th = std::max(1, int(b.h * f + .5f));
            if (tw != b.w || th != b.h) b = rnds::resize(b, tw, th);
        }
    }
    // An unreadable file is remembered too, so it is not opened again for every frame.
    const size_t bytes = b.px.size() + 128;
    auto image = b.empty() ? nullptr : std::make_shared<const rnds::Bitmap>(std::move(b));
    entries.push_front({key, image, bytes});
    total += bytes;
    while (total > limit && entries.size() > 1) { total -= entries.back().bytes; entries.pop_back(); }
    return image;
}
void ImageCache::setLimit(size_t bytes) { limit = bytes; if (total > limit) clear(); }
void ImageCache::clear() { entries.clear(); total = 0; }

Canvas::Canvas(int width, int height, std::string folder) : assets(std::move(folder)), w(width), h(height), scale(width / 640.f) {
    color::theme(false);
    for (auto& s : screen) s.assign(size_t(w) * h, color::ink);
    setKorean(false);
}

void Canvas::setKorean(bool on) {
    if (!on && !latin) latin = rnds::Font::load(systemFont("banana/fonts/Inter-SemiBold.ttf"));
    if ((on || !latin) && !korean) korean = rnds::Font::load(assets + "/fonts/NotoSansKR-600.ttf");
    font = on && korean ? korean : latin ? latin : korean;
    if (!font) throw std::runtime_error("no font found");
    if (on) latin.reset(); else if (latin) korean.reset();      // a few megabytes each: keep only the one in use
}

// The large CJK pixel font is read only once a character needs it.
void Canvas::needGlyphs(const std::u32string& s) {
    if (fallback) return;
    for (char32_t c : s) if (c >= 0x2000 && !font->hasGlyph(c)) {
        fallback = true;
        auto f = rnds::Font::load(systemFont("rnds/fonts/fusion-pixel-12px-proportional-zh_hans.ttf"));
        if (f) rnds::setFallbackFont(f, w == 640 ? 1 : 12, 1.0f);
        return;
    }
}

void Canvas::clear(int s) { std::fill(screen[s].begin(), screen[s].end(), color::ink); }

static uint32_t blend(uint32_t under, uint32_t over, uint32_t a) {
    if (a >= 255) return over;
    uint32_t out = 0;
    for (int shift : {0, 8, 16}) out |= (((over >> shift & 255) * a + (under >> shift & 255) * (255 - a) + 127) / 255) << shift;
    return out;
}

void Canvas::box(int s, int x, int y, int width, int height, int radius, uint32_t c) {
    const int x0 = px(x), y0 = px(y), bw = px(x + width) - x0, bh = px(y + height) - y0;
    const float r = std::min({float(px(radius)), bw / 2.f, bh / 2.f});
    for (int j = std::max(0, -y0); j < bh && y0 + j < h; ++j) {
        const float cy = j + .5f, dy = cy < r ? r - cy : cy > bh - r ? cy - (bh - r) : 0;
        auto row = &screen[s][size_t(y0 + j) * w];
        for (int i = std::max(0, -x0); i < bw && x0 + i < w; ++i) {
            const float cx = i + .5f, dx = cx < r ? r - cx : cx > bw - r ? cx - (bw - r) : 0;
            uint32_t a = 255;
            if (dx > 0 && dy > 0) a = uint32_t(std::clamp(r - std::sqrt(dx * dx + dy * dy) + .5f, 0.f, 1.f) * 255);
            if (a) row[x0 + i] = blend(row[x0 + i], c, a);
        }
    }
}

void Canvas::frame(int s, int x, int y, int width, int height, int radius, int thick, uint32_t c, uint32_t inside) {
    box(s, x, y, width, height, radius, c);
    box(s, x + thick, y + thick, width - 2 * thick, height - 2 * thick, std::max(0, radius - thick), inside);
}

void Canvas::draw(int s, const rnds::Bitmap& b, int left, int top, uint32_t tint) {
    for (int j = std::max(0, -top); j < b.h && top + j < h; ++j) {
        auto row = &screen[s][size_t(top + j) * w];
        for (int i = std::max(0, -left); i < b.w && left + i < w; ++i) {
            const uint8_t* p = &b.px[(size_t(j) * b.w + i) * (b.alpha ? 1 : 4)];
            const uint32_t a = b.alpha ? p[0] : p[3];
            if (a) row[left + i] = blend(row[left + i], b.alpha ? tint : uint32_t(p[0] << 16 | p[1] << 8 | p[2]), a);
        }
    }
}

// Places every font on the baseline of Inter, which the layout is measured for: the Korean font's own is lower.
int Canvas::lift(int size) const { return int(std::lround(font->ascent(float(px(size))) - px(size) * .96875f)); }

// Steps down two sizes before giving up and cutting.
rnds::TextLine Canvas::fit(const std::string& t, int& size, int width, bool& cut) {
    const auto chars = rnds::utf8to32(t);
    needGlyphs(chars);
    cut = false;
    const int least = std::max(12, size - 2), first = size;
    for (; size >= least; --size) {
        auto line = rnds::layoutLine(chars, {font, float(px(size))});
        if (line.width <= px(width)) return line;
    }
    cut = true;
    size = std::min(first, least);
    return rnds::layoutEllipsis(chars, {font, float(px(size))}, px(width));
}

void Canvas::text(int s, const std::string& t, int x, int y, int size, uint32_t c, int width, int align) {
    if (t.empty()) return;
    const int asked = size;
    bool cut;
    const auto line = fit(t, size, width, cut);
    const rnds::TextStyle style{font, float(px(size))};
    const auto b = rnds::renderLine(line, style, 1, font->ascent(style.size));
    const int left = px(x) + int((px(width) - line.width) * align / 2);
    draw(s, b.bmp, left - b.padX, px(y) + (px(asked) - px(size)) / 2 - b.padY - lift(size), c);
}

void Canvas::label(int s, const std::string& t, int x, int y, int size, uint32_t c, int width, int align) {
#ifdef PEEL_BREW_TEST
    int probe = size;
    bool cut;
    fit(t, probe, width, cut);
    if (cut) { ++overflows; fprintf(stderr, "OVERFLOW %d units: %s\n", width, t.c_str()); }
    if (x < 0 || x + width > 640 || y < 0 || y + size > 480) { ++overflows; fprintf(stderr, "OFF SCREEN %d,%d: %s\n", x, y, t.c_str()); }
#endif
    text(s, t, x, y, size, c, width, align);
}

int Canvas::measure(const std::string& t, int size) {
    const auto chars = rnds::utf8to32(t);
    needGlyphs(chars);
    return int(std::ceil(rnds::layoutLine(chars, {font, float(px(size))}).width / scale));
}

// Breaks at spaces, and between CJK characters; closing punctuation never starts a line.
std::vector<std::string> Canvas::wrap(const std::string& t, int size, int width, int maxLines) {
    const auto chars = rnds::utf8to32(t);
    needGlyphs(chars);
    const rnds::TextStyle style{font, float(px(size))};
    auto wide = [](char32_t c) { return (c >= 0x2e80 && c < 0xac00) || (c >= 0xf900 && c < 0xfb00) || (c >= 0xff00 && c < 0xffef); };
    auto closing = [](char32_t c) { return std::u32string(U"，。、：；！？）」』】》,.:;!?)").find(c) != std::u32string::npos; };
    auto utf8 = [](const std::u32string& u) {
        std::string o;
        for (char32_t c : u) {
            if (c < 0x80) o += char(c);
            else if (c < 0x800) { o += char(0xc0 | c >> 6); o += char(0x80 | (c & 63)); }
            else if (c < 0x10000) { o += char(0xe0 | c >> 12); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); }
            else { o += char(0xf0 | c >> 18); o += char(0x80 | (c >> 12 & 63)); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); }
        }
        return o;
    };
    std::vector<std::string> out;
    size_t at = 0;
    while (at < chars.size()) {
        if (maxLines && int(out.size()) == maxLines - 1) {      // the last line takes the rest; text() cuts it
            out.push_back(utf8(chars.substr(at)));
            break;
        }
        size_t end = at, good = at;
        while (end < chars.size() && chars[end] != U'\n') {
            ++end;
            if (rnds::layoutLine(chars.substr(at, end - at), style).width > px(width)) { --end; break; }
            if (end == chars.size() || chars[end] == U'\n' || chars[end] == U' ' ||
                (!closing(chars[end]) && (wide(chars[end]) || wide(chars[end - 1])))) good = end;
        }
        if (end < chars.size() && chars[end] != U'\n') end = good > at ? good : std::max(end, at + 1);
        out.push_back(utf8(chars.substr(at, end - at)));
        at = end;
        if (at < chars.size() && (chars[at] == U' ' || chars[at] == U'\n')) ++at;
    }
    return out;
}

int Canvas::paragraph(int s, const std::string& t, int x, int y, int size, int leading, uint32_t c, int width, int maxLines, int align) {
    const auto lines = wrap(t, size, width, maxLines);
    for (size_t i = 0; i < lines.size(); ++i) {
        // Draw at the wrapped size: text() would shrink a last line that is too long.
        if (i + 1 == lines.size() && measure(lines[i], size) > width) {
            const rnds::TextStyle style{font, float(px(size))};
            const auto line = rnds::layoutEllipsis(rnds::utf8to32(lines[i]), style, px(width));
            const auto b = rnds::renderLine(line, style, 1, font->ascent(style.size));
            draw(s, b.bmp, px(x) - b.padX, px(y + int(i) * leading) - b.padY - lift(size), c);
        } else text(s, lines[i], x, y + int(i) * leading, size, c, width + 1, align);
    }
    return int(lines.size());
}

bool Canvas::picture(int s, const std::string& path, int x, int y, int width, int height, bool pixelArt) {
    const int pw = px(width), ph = px(height);
    const auto b = images.get(path, pw, ph, pixelArt);
    if (!b) return false;
    draw(s, *b, px(x) + (pw - b->w) / 2, px(y) + (ph - b->h) / 2, 0);
    return true;
}

bool Canvas::save(int s, const std::string& path) const {
    std::vector<uint8_t> rgb(size_t(w) * h * 3);
    for (size_t i = 0; i < screen[s].size(); ++i) for (int c = 0; c < 3; ++c) rgb[i * 3 + c] = uint8_t(screen[s][i] >> (16 - 8 * c));
    png_image im;
    memset(&im, 0, sizeof im);
    im.version = PNG_IMAGE_VERSION;
    im.width = unsigned(w); im.height = unsigned(h); im.format = PNG_FORMAT_RGB;
    return png_image_write_to_file(&im, path.c_str(), 0, rgb.data(), 0, nullptr);
}
