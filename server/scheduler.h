#pragma once
#include "job_manager.h"
#include <deque>
#include <string>
#include <utility>
namespace rcc {
// Trusted local work only. One caller, one dispatch at a time.
class Scheduler {
public:
    struct Completion {
        JobManager::Id job;
        std::optional<ExecutionResult> result;
    };
    Scheduler(JobManager& jobs, std::size_t capacity) : jobs_(jobs), capacity_(capacity) {}
    bool enqueue(JobManager::Id id, std::string_view source) {
        if (queue_.size() >= capacity_ || source.empty() || source.size() > 4096 ||
            source.find('\0') != std::string_view::npos || jobs_.state(id) != JobState::running) return false;
        queue_.push_back({id, std::string(source)});
        return true;
    }
    std::optional<Completion> dispatch() {
        if (queue_.empty()) return {};
        auto task = std::move(queue_.front());
        queue_.pop_front();
        return Completion{task.job, jobs_.execute(task.job, task.source.c_str())};
    }
    std::size_t pending() const { return queue_.size(); }
private:
    struct Task { JobManager::Id job; std::string source; };
    JobManager& jobs_;
    std::size_t capacity_;
    std::deque<Task> queue_;
};
}
