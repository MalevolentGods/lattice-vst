#include "media/SampleWorker.h"
#include "Test.h"
#include <future>
using namespace lattice;
void test() {
    Engine e;
    std::promise<void> entered, release;
    auto gate = release.get_future().share();
    SampleWorker worker(e, [&](auto path) {
        if (path == "slow") {
            entered.set_value();
            gate.wait();
        }
        if (path == "bad")
            return Loaded{{}, {}, "bad data"};
        Loaded result;
        result.ref.name = path.string();
        result.sample = std::make_unique<Sample>();
        result.sample->rate = 48000;
        result.sample->left.push_back(path == "new" ? 1.f : .5f);
        return result;
    });
    CHECK(!worker.drop(0, {"a", "b"}));
    CHECK(worker.drop(0, {"first"}));
    worker.wait();
    CHECK(!worker.drop(0, {"one", "two"}) && e.pool.staged(0));
    CHECK(worker.drop(0, {"slow"}));
    entered.get_future().wait();
    e.process({}, 1, {}, {});
    auto duringLoad = e.coordinator.current.value.slots[0].sample;
    worker.drop(0, {"new"});
    release.set_value();
    CHECK(!duringLoad);
    worker.wait();
    e.process({}, 1, {}, {});
    auto handle = e.coordinator.current.value.slots[0].sample;
    CHECK(handle && e.pool.lookup(handle)->left.front() == 1);
    CHECK(worker.drop(0, {"superseded"}));
    worker.wait();
    CHECK(e.pool.staged(0));
    CHECK(worker.drop(0, {"bad"}));
    worker.wait();
    e.process({}, 1, {}, {});
    CHECK(!worker.error(0).empty() && e.coordinator.current.value.slots[0].sample == handle);
    worker.clear(0);
    CHECK(worker.drop(0, {"bad"}));
    worker.wait();
    worker.cancel(0);
    e.process({}, 1, {}, {});
    CHECK(!e.coordinator.current.value.slots[0].sample);
    {
        Engine full;
        SampleWorker rack(full, [](auto path) {
            auto sample = std::make_unique<Sample>();
            sample->rate = 96000;
            sample->left.resize(2880000);
            sample->right.resize(2880000);
            return Loaded{{path.string(), path.string(), std::string(64, 'a')}, std::move(sample), {}};
        });
        full.prepare(48000);
        for (int i = 0; i < 6; ++i)
            rack.drop(i, {"full"});
        rack.wait();
        full.process({}, 1, {}, {});
        auto first = full.coordinator.current.value.slots[0].sample;
        rack.drop(0, {"replacement"});
        rack.wait();
        full.process({1. / 24000, 120, 48000, 1}, 1, {}, {});
        CHECK(full.pool.lookup(first)->left.size() == 2880000);
        CHECK(rack.project().samples[0]->name == "replacement");
        auto project = rack.project();
        project.samples.fill(std::nullopt);
        CHECK(rack.restore(project, true));
        full.process({}, 1, {}, {});
        CHECK(!rack.project().samples[0]);
        rack.drop(2, {"teardown"});
    }
    {
        Engine recalling;
        std::promise<void> started, finish;
        auto done = finish.get_future().share();
        SampleWorker queue(recalling, [&](auto) {
            started.set_value();
            done.wait();
            return Loaded{{}, {}, "missing"};
        });
        Project project;
        project.samples[1] = SampleRef{"a.wav", "/a.wav", std::string(64, 'a')};
        auto recall = std::async(std::launch::async, [&] { return queue.restore(project, false); });
        started.get_future().wait();
        bool accepted = queue.drop(1, {"stale"});
        finish.set_value();
        CHECK(recall.get() && !accepted);
        queue.wait();
        CHECK(queue.state().slots[1].status == "Missing");
    }
    for (int i = 0; i < 32; ++i) {
        auto sample = std::make_unique<Sample>();
        if (i >= 24)
            CHECK(!e.pool.store(std::move(sample)));
        else
            e.pool.store(std::move(sample));
    }
}
