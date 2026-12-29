CXX ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall

demo: demo.cpp vga.hpp vga_font.h
	$(CXX) $(CXXFLAGS) -o demo demo.cpp

clean:
	rm -f demo

.PHONY: clean
