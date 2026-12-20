#pragma once
#include "engine/Performance.h"
#include <span>
namespace lattice {
struct Point {
    int offset;
    double value;
};
struct Queue {
    int id, count;
    void* data;
    bool (*read)(void*, int, Point&);
};
double get(const Performance&, int);
void set(Performance&, int, double);
struct Controls {
    bool invalid{}, overflow{};
    void begin(const Performance&, std::span<const Queue>, int);
    void apply(Performance&, int);

  private:
    struct Cursor {
        Queue queue{};
        int index{}, target{}, previous{-1}, last{-1};
        bool midi{}, continuous{}, pending{}, discard{}, buffered{};
        Point next{}, lookahead{};
    };
    Cursor cursors[53]{};
    double history[67]{};
    bool initialized{};
    int count{}, limit{};
    void advance(Cursor&);
};
} // namespace lattice
