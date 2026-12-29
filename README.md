# vga

A VGA text-mode screen in one C++ header: 80×25 cells, the 16-colour palette, CP437 box drawing,
real 8×16 glyphs. Render it to ANSI or to a picture.

```cpp
#include "vga.hpp"

vga::Screen s(80, 25);
s.box(0, 0, 40, 10, vga::LIGHTGREY, vga::BLACK);
s.print(2, 1, "hello", vga::YELLOW, vga::BLACK);
std::cout << s.toANSI();     // to the terminal
s.toPPM("shot.ppm");         // 8x16 font, real colours
```

## What's in it

| file | what |
| ---- | ---- |
| `vga.hpp` | the screen: `clear`, `put`, `print`, `fill`, `box`, `hline`, `vline`, `toANSI`, `toPPM` |
| `vga_font.h` | the 8×16 glyph bitmaps (ASCII 32–126 + CP437 box drawing) |
| `demo.cpp` | draws a small screen and writes both outputs |

Colours are the real VGA palette — `vga::BLACK` … `vga::WHITE`, 16 of them. Box drawing uses the
CP437 characters (`┌ ─ ┐ │ └ ┘`) and `█` for bars.

`toANSI()` emits 256-colour escapes, one line per row. `toPPM()` writes a P6 PPM where every cell
is an 8×16 block in its own colours.

## Build

```
c++ -std=c++17 -O2 -o demo demo.cpp
./demo shot.ppm
```

Header-only, no dependencies. The glyphs come from Px437 IBM VGA 8x16 by VileR (The Ultimate
Oldschool PC Font Pack, CC BY-SA 4.0).

## License

MIT (the font bitmaps keep their CC BY-SA 4.0 licence).
