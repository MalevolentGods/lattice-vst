#pragma once
#include "engine/Engine.h"
#include "media/SampleRef.h"
#include "state/Project.h"
#include <condition_variable>
#include <functional>
#include <future>
#include <optional>
#include <thread>

namespace lattice {
class SampleWorker {
  public:
    using Loader = std::function<Loaded(const std::filesystem::path&)>;
    explicit SampleWorker(Engine&, Loader = decode);
    ~SampleWorker();
    bool drop(int, const std::vector<std::string>&);
    void clear(int);
    bool relink(int, std::string);
    bool approve(int, std::string expected = {});
    void cancel(int);
    void wait();
    std::string error(int);
    struct Info {
        SampleRef ref;
        std::string status;
        SampleRef proposed;
    };
    struct State {
        Snapshot snapshot;
        std::string name;
        std::array<Info, 6> slots;
        std::array<std::string, 6> errors;
    };
    bool restore(Project, bool live);
    Project project();
    State state(bool save = false);

  private:
    Engine& engine;
    Loader loader;
    std::mutex mutex;
    std::condition_variable wake;
    struct Job {
        uint64_t epoch{}, generation{};
        std::string path;
        uint64_t handle{};
        std::string confirmed;
    };
    std::array<std::optional<Job>, 6> jobs;
    std::array<uint64_t, 6> epochs{};
    std::array<bool, 6> loading{};
    std::array<std::string, 6> errors;
    std::array<Info, SamplePool::capacity + 1> metadata;
    std::packaged_task<bool()> restoreJob;
    bool working{}, closing{}, recalling{};
    std::thread thread;
    void run();
    bool recover(int, std::string, bool, const std::string&);
    void complete(int, const Job&, Loaded);
    bool pending() const;
};
} // namespace lattice
