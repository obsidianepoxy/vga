// vga.hpp — a tiny VGA text-mode screen: 80x25 cells, the 16-colour palette, CP437 box drawing.
//
//   vga::Screen s(80, 25);
//   s.print(1, 1, "hello", vga::YELLOW, vga::BLUE);
//   s.box(0, 0, 40, 10, vga::LIGHTGREY, vga::BLACK);
//   std::cout << s.toANSI();          // to the terminal
//   s.toPPM("shot.ppm");              // 8x16 font, real colours
//
// Header-only. The glyph bitmaps live in vga_font.h.

#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "vga_font.h"

namespace vga {

enum Color : uint8_t {
    BLACK = 0, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LIGHTGREY,
    DARKGREY, LIGHTBLUE, LIGHTGREEN, LIGHTCYAN, LIGHTRED, LIGHTMAGENTA, YELLOW, WHITE
};

// the 16 VGA colours, as RGB
static const uint8_t PALETTE[16][3] = {
    {0, 0, 0},       {0, 0, 170},     {0, 170, 0},     {0, 170, 170},
    {170, 0, 0},     {170, 0, 170},   {170, 85, 0},    {170, 170, 170},
    {85, 85, 85},    {85, 85, 255},   {85, 255, 85},   {85, 255, 255},
    {255, 85, 85},   {255, 85, 255},  {255, 255, 85},  {255, 255, 255}
};

// VGA colour -> xterm 256-colour index, for toANSI()
static const int ANSI_INDEX[16] = {0, 4, 2, 6, 1, 5, 3, 7, 8, 12, 10, 14, 9, 13, 11, 15};

struct Cell {
    uint32_t cp;
    uint8_t fg;
    uint8_t bg;
};

class Screen {
public:
    Screen(int w = 80, int h = 25)
        : w_(w), h_(h), cells_(static_cast<size_t>(w) * h, Cell{32, LIGHTGREY, BLACK}) {}

    int width() const { return w_; }
    int height() const { return h_; }

    void clear(uint8_t fg = LIGHTGREY, uint8_t bg = BLACK) {
        for (auto &c : cells_) { c.cp = 32; c.fg = fg; c.bg = bg; }
    }

    void put(int x, int y, uint32_t cp, uint8_t fg, uint8_t bg) {
        if (x < 0 || y < 0 || x >= w_ || y >= h_) return;
        cells_[static_cast<size_t>(y) * w_ + x] = Cell{cp, fg, bg};
    }

    // writes UTF-8 text, one cell per code point
    void print(int x, int y, const std::string &text, uint8_t fg, uint8_t bg) {
        size_t i = 0;
        int cx = x;
        while (i < text.size()) {
            uint32_t cp;
            unsigned char c = static_cast<unsigned char>(text[i]);
            if (c < 0x80) { cp = c; i += 1; }
            else if ((c >> 5) == 0x6 && i + 1 < text.size()) {
                cp = ((c & 0x1F) << 6) | (static_cast<unsigned char>(text[i + 1]) & 0x3F); i += 2;
            } else if ((c >> 4) == 0xE && i + 2 < text.size()) {
                cp = ((c & 0x0F) << 12) | ((static_cast<unsigned char>(text[i + 1]) & 0x3F) << 6) |
                     (static_cast<unsigned char>(text[i + 2]) & 0x3F); i += 3;
            } else if ((c >> 3) == 0x1E && i + 3 < text.size()) {
                cp = ((c & 0x07) << 18) | ((static_cast<unsigned char>(text[i + 1]) & 0x3F) << 12) |
                     ((static_cast<unsigned char>(text[i + 2]) & 0x3F) << 6) |
                     (static_cast<unsigned char>(text[i + 3]) & 0x3F); i += 4;
            } else { cp = '?'; i += 1; }
            put(cx++, y, cp, fg, bg);
        }
    }

    void fill(int x, int y, int w, int h, uint32_t cp, uint8_t fg, uint8_t bg) {
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                put(x + i, y + j, cp, fg, bg);
    }

    void hline(int x, int y, int len, uint32_t cp, uint8_t fg, uint8_t bg) {
        for (int i = 0; i < len; i++) put(x + i, y, cp, fg, bg);
    }

    void vline(int x, int y, int len, uint32_t cp, uint8_t fg, uint8_t bg) {
        for (int i = 0; i < len; i++) put(x, y + i, cp, fg, bg);
    }

    // a CP437 single-line box: ┌─┐ │ └─┘
    void box(int x, int y, int w, int h, uint8_t fg, uint8_t bg) {
        if (w < 2 || h < 2) return;
        put(x, y, 0x250C, fg, bg);                 put(x + w - 1, y, 0x2510, fg, bg);
        put(x, y + h - 1, 0x2514, fg, bg);         put(x + w - 1, y + h - 1, 0x2518, fg, bg);
        hline(x + 1, y, w - 2, 0x2500, fg, bg);
        hline(x + 1, y + h - 1, w - 2, 0x2500, fg, bg);
        vline(x, y + 1, h - 2, 0x2502, fg, bg);
        vline(x + w - 1, y + 1, h - 2, 0x2502, fg, bg);
    }

    // the screen as an ANSI escape sequence (256-colour), one line per row
    std::string toANSI() const {
        std::string out;
        for (int y = 0; y < h_; y++) {
            int lastFg = -1, lastBg = -1;
            for (int x = 0; x < w_; x++) {
                const Cell &c = cells_[static_cast<size_t>(y) * w_ + x];
                if (c.fg != lastFg || c.bg != lastBg) {
                    out += "\x1b[38;5;" + std::to_string(ANSI_INDEX[c.fg & 15]) +
                           ";48;5;" + std::to_string(ANSI_INDEX[c.bg & 15]) + "m";
                    lastFg = c.fg; lastBg = c.bg;
                }
                out += utf8(c.cp);
            }
            out += "\x1b[0m\n";
        }
        return out;
    }

    // writes a P6 PPM: every cell becomes an 8x16 block in its own colours
    bool toPPM(const std::string &path) const {
        const int CW = 8, CH = 16;
        FILE *f = std::fopen(path.c_str(), "wb");
        if (!f) return false;
        std::fprintf(f, "P6\n%d %d\n255\n", w_ * CW, h_ * CH);
        std::vector<uint8_t> row(static_cast<size_t>(w_) * CW * 3);
        for (int y = 0; y < h_; y++) {
            for (int gy = 0; gy < CH; gy++) {
                for (int x = 0; x < w_; x++) {
                    const Cell &c = cells_[static_cast<size_t>(y) * w_ + x];
                    const Glyph *g = glyph(c.cp);
                    uint8_t bits = g ? g->bits[gy] : 0;
                    const uint8_t *bg = PALETTE[c.bg & 15];
                    const uint8_t *fg = PALETTE[c.fg & 15];
                    for (int gx = 0; gx < CW; gx++) {
                        bool on = (bits >> (7 - gx)) & 1;
                        const uint8_t *px = on ? fg : bg;
                        size_t o = (static_cast<size_t>(x) * CW + gx) * 3;
                        row[o] = px[0]; row[o + 1] = px[1]; row[o + 2] = px[2];
                    }
                }
                std::fwrite(row.data(), 1, row.size(), f);
            }
        }
        std::fclose(f);
        return true;
    }

private:
    static std::string utf8(uint32_t cp) {
        std::string s;
        if (cp < 0x80) s += static_cast<char>(cp);
        else if (cp < 0x800) {
            s += static_cast<char>(0xC0 | (cp >> 6));
            s += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            s += static_cast<char>(0xE0 | (cp >> 12));
            s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            s += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            s += static_cast<char>(0xF0 | (cp >> 18));
            s += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            s += static_cast<char>(0x80 | (cp & 0x3F));
        }
        return s;
    }

    int w_, h_;
    std::vector<Cell> cells_;
};

} // namespace vga
