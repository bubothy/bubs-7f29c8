#pragma once
#include "job_manager.h"
#include "task_queue.h"
#include <cmath>
#include <map>
#include <vector>
#include <algorithm>
namespace rcc {
// Explicit host-driven fixed steps. No sleeping or background threads.
class EngineClock {
public:
    explicit EngineClock(JobManager& jobs): jobs_(jobs) {}
    std::optional<TaskQueue::Id> schedule(std::uint64_t delayTicks) { if(jobs_.closed()) return {}; return tasks_.schedule(delayTicks); }
    bool cancel(TaskQueue::Id id) { if(!tasks_.cancel(id)) return false; resumes_.erase(id); return true; }
    // Schedule one resume of an already suspended host coroutine.
    std::optional<TaskQueue::Id> scheduleResume(JobManager::Id job, std::uint64_t coroutine, std::uint64_t delayTicks) {
        if(!coroutine || jobs_.state(job)!=JobState::running) return {};
        auto generation=jobs_.coroutineGeneration(job,coroutine);
        if(!generation) return {};
        for(const auto& [id,target]:resumes_) if(target.job==job && target.coroutine==coroutine) return {};
        auto id=schedule(delayTicks);
        if(id) resumes_.emplace(*id,Resume{job,coroutine,*generation});
        return id;
    }
    bool attach(JobManager::Id id) {
        if (jobs_.state(id)!=JobState::running || std::find(ids_.begin(),ids_.end(),id)!=ids_.end()) return false;
        ids_.push_back(id);
        return true;
    }
    bool detach(JobManager::Id id) { return std::erase(ids_,id)!=0; }
    struct Report { unsigned steps=0; std::size_t delivered=0, failed=0; double droppedSeconds=0; std::vector<TaskQueue::Id> ready; std::size_t resumed=0, resumeRejected=0, resumeFailed=0, simulationFailed=0; };
    std::optional<Report> advance(double seconds) {
        return advance(seconds, [](JobManager::Id, DataModel&) { return true; });
    }
    // Host-owned simulation runs after coroutine resumes, before each job's
    // frame listeners. The callback must not mutate the clock or job registry.
    template<class Simulate>
    std::optional<Report> advance(double seconds, Simulate&& simulate) {
        if (!std::isfinite(seconds)||seconds<0||seconds>60||jobs_.closed()) return {};
        Report report;
        accumulator_+=seconds;
        while (accumulator_>=step && report.steps<8) {
            accumulator_-=step;
            ++report.steps;
            auto ready=tasks_.advance();
            report.ready.insert(report.ready.end(),ready.begin(),ready.end());
            for(auto id:ready) {
                auto it=resumes_.find(id);
                if(it==resumes_.end()) continue;
                auto target=it->second;
                resumes_.erase(it);
                if(jobs_.coroutineGeneration(target.job,target.coroutine)!=target.generation) { ++report.resumeRejected; continue; }
                auto result=jobs_.resumeCoroutine(target.job,target.coroutine);
                if(!result || result->category=="invalid_coroutine_state" || result->category=="coroutine_capacity") ++report.resumeRejected;
                else if((result->status!=0 && result->category!="yielded") || !result->accountingOk) ++report.resumeFailed;
                else ++report.resumed;
            }
            for(auto it=ids_.begin();it!=ids_.end();) {
                auto* world=jobs_.world(*it);
                if(!world) { it=ids_.erase(it); continue; }
                if(!simulate(*it,*world)) {
                    ++report.simulationFailed;
                    it=ids_.erase(it);
                    continue;
                }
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
    struct Resume { JobManager::Id job; std::uint64_t coroutine; std::uint64_t generation; };
    std::map<TaskQueue::Id,Resume> resumes_;
    std::vector<JobManager::Id> ids_;
    double accumulator_=0;
};
}
