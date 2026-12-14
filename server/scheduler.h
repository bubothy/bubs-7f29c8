#pragma once
#include "job_manager.h"
#include <deque>
#include <algorithm>
#include <string>
#include <utility>
namespace rcc {
// Trusted local work only. One caller, one dispatch at a time.
class Scheduler {
public:
    struct Stats {
        std::uint64_t accepted=0, rejected=0, dispatched=0, skipped=0, cancelled=0;
        std::size_t pending=0;
    };
    Stats stats() const { auto s=totals_; s.pending=queue_.size(); return s; }
    struct Completion {
        JobManager::Id job;
        std::optional<ExecutionResult> result;
    };
    Scheduler(JobManager& jobs, std::size_t capacity) : jobs_(jobs), capacity_(capacity) {}
    bool enqueue(JobManager::Id id, std::string_view source) {
        if (closed_ || jobs_.closed() || queue_.size() >= capacity_ || source.empty() || source.size() > 4096 ||
            source.find('\0') != std::string_view::npos || jobs_.state(id) != JobState::running) { ++totals_.rejected; return false; }
        queue_.push_back({id, std::string(source)});
        ++totals_.accepted;
        return true;
    }
    std::optional<Completion> dispatch() {
        if (closed_ || jobs_.closed() || queue_.empty()) return {};
        auto task = std::move(queue_.front());
        queue_.pop_front();
        auto result=jobs_.execute(task.job, task.source.c_str());
        ++totals_.dispatched;
        if (!result) ++totals_.skipped;
        return Completion{task.job, result};
    }
    std::size_t cancel(JobManager::Id id) {
        auto n=std::erase_if(queue_, [id](const Task& task) { return task.job == id; });
        totals_.cancelled += n;
        return n;
    }
    bool shutdown() {
        closed_ = true;
        totals_.cancelled += queue_.size();
        queue_.clear();
        return jobs_.shutdown();
    }
    bool closed() const { return closed_; }
    std::size_t pending() const { return queue_.size(); }
private:
    struct Task { JobManager::Id job; std::string source; };
    JobManager& jobs_;
    std::size_t capacity_;
    std::deque<Task> queue_;
    Stats totals_;
    bool closed_ = false;
};
}
