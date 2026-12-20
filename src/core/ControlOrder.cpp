#include "core/ControlOrder.h"
#include <cmath>
namespace lattice {
double get(const Performance& v, int id) {
    auto& p = v.pattern;
    switch (id) {
    case 1:
        return v.bypass;
    case 10:
        return p.mode == Mode::euclidean;
    case 11:
        return p.map.x;
    case 12:
        return p.map.y;
    case 13:
        return p.map.variation == Variation::swing;
    case 14:
        return p.map.amount;
    }
    if (id >= 20 && id <= 22)
        return p.map.density[id - 20];
    if (id >= 30 && id <= 32)
        return p.euclidean.density[id - 30];
    if (id >= 40 && id <= 42)
        return (p.euclidean.length[id - 40] - 1) / 31.;
    if (id >= 51 && id <= 56)
        return v.slots[id - 51].level;
    if (id >= 61 && id <= 66)
        return v.slots[id - 61].mute;
    return 0;
}
void set(Performance& v, int id, double x) {
    if (!normalized(x))
        return;
    auto& p = v.pattern;
    switch (id) {
    case 1:
        v.bypass = x >= .5;
        break;
    case 10:
        p.mode = x >= .5 ? Mode::euclidean : Mode::map;
        break;
    case 11:
        p.map.x = x;
        break;
    case 12:
        p.map.y = x;
        break;
    case 13:
        p.map.variation = x >= .5 ? Variation::swing : Variation::randomness;
        break;
    case 14:
        p.map.amount = x;
        break;
    }
    if (id >= 20 && id <= 22)
        p.map.density[id - 20] = x;
    if (id >= 30 && id <= 32)
        p.euclidean.density[id - 30] = x;
    if (id >= 40 && id <= 42)
        p.euclidean.length[id - 40] = 1 + int(x * 31 + .5);
    if (id >= 51 && id <= 56)
        v.slots[id - 51].level = x;
    if (id >= 61 && id <= 66)
        v.slots[id - 61].mute = x >= .5;
}

// Read at most one group per cursor per frame. A discarded group is a
// gap in a curve, so a later point cannot override its rejection.
void Controls::advance(Cursor& c) {
    c.pending = false;
    c.discard = true;
    auto& q = c.queue;
    auto read = [&](int i, Point& p) {
        if (!q.read(q.data, i, p) || p.offset < 0 || p.offset >= limit || p.offset < c.last) {
            invalid = true;
            return false;
        }
        return true;
    };
    if (c.index >= q.count)
        return;
    int start = c.index;
    while (c.index < q.count) {
        Point point;
        if (c.buffered) {
            point = c.lookahead;
            c.buffered = false;
        } else if (!read(c.index, point))
            return;
        if (c.index == start) {
            c.next.offset = point.offset;
            c.last = point.offset;
        } else if (point.offset != c.last) {
            c.buffered = true;
            c.lookahead = point;
            break;
        }
        if (c.index - start == 8) {
            c.discard = true;
            overflow = true;
            int low = c.index + 1, high = q.count;
            while (low < high) {
                int mid = low + (high - low) / 2;
                Point probe;
                if (!read(mid, probe))
                    return;
                if (probe.offset == c.last)
                    low = mid + 1;
                else
                    high = mid;
            }
            c.index = low;
            break;
        }
        ++c.index;
        if (normalized(point.value)) {
            c.next.value = point.value;
            c.discard = false;
        } else
            invalid = true;
    }
    c.pending = true;
}

void Controls::begin(const Performance& v, std::span<const Queue> queues, int frames) {
    invalid = frames < 0 || queues.size() > 53;
    overflow = false;
    limit = std::max(frames, 1);
    if (!initialized) {
        for (auto p : parameters)
            history[p.id] = get(v, p.id);
        initialized = true;
    }
    count = 0;
    queues = queues.first(std::min<size_t>(53, queues.size()));
    bool seen[2][67]{};
    for (bool midi : {true, false})
        for (auto q : queues) {
            if ((q.id >= 1000) != midi)
                continue;
            int id = midi ? q.id - 1000 : q.id;
            auto p = std::ranges::find(parameters, id, &Parameter::id);
            if (p == std::end(parameters) || (midi && (p->bypass || !v.mapped(id))))
                continue;
            if (seen[midi][id] || q.count < 0 || !q.read) {
                invalid = true;
                continue;
            }
            seen[midi][id] = true;
            if (!q.count)
                continue;
            auto& c = cursors[count++];
            c = Cursor{};
            c.queue = q;
            c.target = id;
            c.midi = midi;
            c.continuous = !midi && !p->steps;
            advance(c);
        }
}

void Controls::apply(Performance& v, int frame) {
    for (int i = 0; i < count; ++i) {
        auto& c = cursors[i];
        if (!c.pending)
            continue;
        bool exact = frame == c.next.offset;
        if (!c.discard && (exact || c.continuous)) {
            auto& base = history[c.target];
            double x = c.next.value;
            if (!exact)
                x = std::lerp(base, x, double(frame - c.previous) / (c.next.offset - c.previous));
            set(v, c.target, x);
            if (!c.midi && exact)
                base = x;
        }
        if (exact) {
            c.previous = frame;
            advance(c);
        }
    }
}
} // namespace lattice
