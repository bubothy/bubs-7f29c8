#pragma once
#include "engine_clock.h"
#include "world_physics.h"
#include <iostream>

// One host, live job and fixed-step world per test process.
struct PhysicsFixture {
    rcc::PhysicsLibrary library;
    rcc::JobManager jobs{1};
    rcc::EngineClock clock{jobs};
    rcc::JobManager::Id job=0;
    std::unique_ptr<rcc::WorldPhysics> world;
    bool start() {
        auto id=jobs.create();
        if(!id || !jobs.start(*id) || !clock.attach(*id)) return false;
        job=*id;
        world=std::make_unique<rcc::WorldPhysics>(library,*jobs.world(job));
        return true;
    }
    bool run(const char* label,const char* source) {
        auto r=jobs.execute(job,source);
        if(r && !r->status && r->accountingOk && r->number==1) return true;
        std::cerr<<label<<" failed "<<(r?r->category:"job unavailable")<<" value "<<(r?r->number.value_or(-1):-1)<<'\n';
        return false;
    }
    bool step(int ticks) {
        for(int i=0;i<ticks;++i) {
            auto report=clock.advance(clock.step,[&](auto id,auto& model) {
                return id==job && jobs.world(id)==&model && world->step();
            });
            if(!report || report->delivered!=1 || report->simulationFailed) {
                std::cerr<<"Failed on fixed step "<<i<<'\n';
                return false;
            }
        }
        return true;
    }
};
