#pragma once
#include "job_manager.h"
#include "task_queue.h"
#include <cmath>
#include <vector>
#include <algorithm>
namespace rcc {
// Explicit host-driven fixed steps. No sleeping or background threads.
class EngineClock {
public:
    explicit EngineClock(JobManager& jobs): jobs_(jobs) {}
    std::optional<TaskQueue::Id> schedule(std::uint64_t delayTicks) { if(jobs_.closed()) return {}; return tasks_.schedule(delayTicks); }
    bool cancel(TaskQueue::Id id) { return tasks_.cancel(id); }
    bool attach(JobManager::Id id) {
        if (jobs_.state(id)!=JobState::running || std::find(ids_.begin(),ids_.end(),id)!=ids_.end()) return false;
        ids_.push_back(id);
        return true;
    }
    bool detach(JobManager::Id id) { return std::erase(ids_,id)!=0; }
    struct Report { unsigned steps=0; std::size_t delivered=0, failed=0; double droppedSeconds=0; std::vector<TaskQueue::Id> ready; };
    std::optional<Report> advance(double seconds) {
        if (!std::isfinite(seconds)||seconds<0||seconds>60||jobs_.closed()) return {};
        Report report;
        accumulator_+=seconds;
        while (accumulator_>=step && report.steps<8) {
            accumulator_-=step;
            ++report.steps;
            auto ready=tasks_.advance();
            report.ready.insert(report.ready.end(),ready.begin(),ready.end());
            for(auto it=ids_.begin();it!=ids_.end();) {
                auto result=jobs_.emit(*it,step);
                if(!result) { it=ids_.erase(it); continue; }
                if(result->status!=0||!result->accountingOk) { ++report.failed; it=ids_.erase(it); }
                else { ++report.delivered; ++it; }
            }
        }
        if(accumulator_>=step) {
            const double remainder=std::fmod(accumulator_,step);
            report.droppedSeconds=accumulator_-remainder;
            accumulator_=remainder;
        }
        return report;
    }
    static constexpr double step=1.0/60.0;
private:
    JobManager& jobs_;
    TaskQueue tasks_;
    std::vector<JobManager::Id> ids_;
    double accumulator_=0;
};
}
