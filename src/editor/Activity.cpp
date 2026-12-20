#include "editor/Layout.h"
#include <cmath>
namespace lattice {
int cycle(double q, int length) {
    return int((int64_t(std::floor(4 * q + 1e-9)) % length + length) % length);
}
void Lights::update(const Activity& current, bool attach) {
    for (int i = 0; i < 6; ++i) {
        path[i] = attach ? 0 : current.paths[i] != previous.paths[i] ? 1 : path[i] * .83;
        onset[i] = attach ? 0 : current.starts[i] != previous.starts[i] ? 1 : onset[i] * .83;
    }
    previous = current;
}
} // namespace lattice
