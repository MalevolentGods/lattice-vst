#pragma once
#include "ModuleHost.h"
#include <chrono>
#include <thread>
#ifdef __APPLE__
extern "C" void diskHold(bool);
extern "C" int diskState();
#endif
namespace host {
struct SlowDisk {
    void start(IComponent& c, int gen, int request) {
#ifdef __APPLE__
        diskHold(true);
        HostMessage m;
        m.setMessageID("lattice.rack");
        auto a = m.getAttributes();
        a->setInt("version", 1);
        a->setInt("generation", gen);
        a->setInt("request", request);
        a->setInt("slot", 0);
        a->setInt("action", 1);
        std::string file = FIXTURES "/2-int.wav";
        a->setBinary("path", file.data(), uint32(file.size()));
        CHECK(FUnknownPtr<IConnectionPoint>(&c)->notify(&m) == kResultOk);
        for (int i = 0; i < 500 && diskState() != 2; ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        CHECK(diskState() == 2);
#endif
    }
    ~SlowDisk() {
#ifdef __APPLE__
        diskHold(false);
#endif
    }
};
} // namespace host
