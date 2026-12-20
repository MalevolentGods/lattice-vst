// Loaded only by the diagnostic test executable, never by the instrument.
#include <cstdio>
#include <cstdlib>
#include <new>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>

namespace {
thread_local bool active;
thread_local unsigned violations;
void hit() {
    if (active)
        ++violations;
}
} // namespace
extern "C" void guardBegin() {
    violations = 0;
    active = true;
}
extern "C" unsigned guardEnd() {
    active = false;
    return violations;
}

#define WATCH(result, name, params, args)                                                               \
    static result guard_##name params {                                                                 \
        hit();                                                                                          \
        return name args;                                                                               \
    }                                                                                                   \
    __attribute__((used, section("__DATA,__interpose"))) static const struct {                          \
        decltype(&guard_##name) replacement;                                                            \
        decltype(&name) original;                                                                       \
    } pair_##name = {guard_##name, name}

WATCH(void*, malloc, (size_t size), (size));
WATCH(void*, calloc, (size_t n, size_t size), (n, size));
WATCH(void*, realloc, (void* ptr, size_t size), (ptr, size));
WATCH(void, free, (void* ptr), (ptr));
WATCH(int, pthread_mutex_lock, (pthread_mutex_t * m), (m));
WATCH(int, pthread_cond_wait, (pthread_cond_t * c, pthread_mutex_t* m), (c, m));
WATCH(int, pthread_rwlock_rdlock, (pthread_rwlock_t * m), (m));
WATCH(int, pthread_rwlock_wrlock, (pthread_rwlock_t * m), (m));
WATCH(int, usleep, (useconds_t n), (n));
WATCH(int, nanosleep, (const timespec* n, timespec* r), (n, r));
WATCH(FILE*, fopen, (const char* name, const char* mode), (name, mode));
WATCH(size_t, fwrite, (const void* buf, size_t n, size_t k, FILE* file), (buf, n, k, file));
WATCH(int, puts, (const char* text), (text));
WATCH(ssize_t, write, (int fd, const void* data, size_t len), (fd, data, len));
WATCH(ssize_t, read, (int fd, void* data, size_t len), (fd, data, len));
