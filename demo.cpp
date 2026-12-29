// demo.cpp — draws a little screen and writes it out two ways.

#include <iostream>
#include <string>

#include "vga.hpp"

int main(int argc, char **argv) {
    vga::Screen s(60, 16);
    s.clear(vga::LIGHTGREY, vga::BLACK);

    s.box(0, 0, 60, 16, vga::LIGHTGREY, vga::BLACK);
    s.print(2, 1, "vga.hpp", vga::YELLOW, vga::BLACK);
    s.print(11, 1, "— an 80x25 text screen, in a header", vga::DARKGREY, vga::BLACK);

    s.print(2, 3, "16 colours, 8x16 glyphs, CP437 box drawing.", vga::LIGHTGREY, vga::BLACK);

    s.print(2, 5, "  colour   ", vga::BLACK, vga::LIGHTGREY);
    s.print(13, 5, "  fg  ", vga::BLACK, vga::YELLOW);
    s.print(20, 5, "  bg  ", vga::BLACK, vga::LIGHTBLUE);
    s.print(27, 5, "  red  ", vga::WHITE, vga::RED);
    s.print(35, 5, "  green  ", vga::BLACK, vga::LIGHTGREEN);

    // a tiny bar chart with block characters
    const char *labels[5] = {"mon", "tue", "wed", "thu", "fri"};
    int values[5] = {3, 7, 5, 9, 4};
    for (int i = 0; i < 5; i++) {
        s.print(2, 7 + i, labels[i], vga::CYAN, vga::BLACK);
        for (int k = 0; k < values[i]; k++) s.put(7 + k, 7 + i, 0x2588, vga::GREEN, vga::BLACK);
        s.print(7 + values[i] + 1, 7 + i, std::to_string(values[i]), vga::LIGHTGREY, vga::BLACK);
    }

    s.print(2, 14, "toANSI() -> the terminal,  toPPM() -> a picture", vga::DARKGREY, vga::BLACK);

    std::cout << s.toANSI();

    std::string out = (argc > 1) ? argv[1] : "demo.ppm";
    if (s.toPPM(out)) std::cerr << "wrote " << out << " (" << s.width() * 8 << "x" << s.height() * 16 << ")\n";
    return 0;
}
