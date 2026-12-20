#include "vst3/Plugin.h"

namespace lattice::plugin {
static bool point(void* ptr, int index, Point& p) {
    return static_cast<IParamValueQueue*>(ptr)->getPoint(index, p.offset, p.value) == kResultOk;
}
std::span<const Queue> inputs(IParameterChanges* changes, Queue (&storage)[53]) {
    size_t count = 0;
    if (changes) {
        int total = std::min<int>(53, changes->getParameterCount());
        for (int i = 0; i < total; ++i) {
            auto* q = changes->getParameterData(i);
            if (q)
                storage[count++] = {int(q->getParameterId()), q->getPointCount(), q, point};
        }
    }
    return {storage, count};
}
} // namespace lattice::plugin
