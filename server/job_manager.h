#pragma once
#include <cstdint>
#include <cstddef>
#include <map>
#include <optional>
#include <limits>
namespace rcc {
enum class JobState { created, running, stopped, failed };
class JobManager {
public:
    using Id = std::uint64_t;
    explicit JobManager(std::size_t capacity) : capacity_(capacity) {}
    std::optional<Id> create() {
        if (jobs_.size() >= capacity_ || next_ == std::numeric_limits<Id>::max()) return {};
        const auto id = next_;
        jobs_.emplace(id, JobState::created);
        ++next_;
        return id;
    }
    std::optional<JobState> state(Id id) const {
        auto it = jobs_.find(id);
        if (it == jobs_.end()) return {};
        return it->second;
    }
    bool start(Id id) { return transition(id, JobState::created, JobState::running); }
    bool finish(Id id, bool success) {
        return transition(id, JobState::running, success ? JobState::stopped : JobState::failed);
    }
    bool remove(Id id) {
        auto s = state(id);
        if (!s || *s == JobState::running) return false;
        return jobs_.erase(id) == 1;
    }
    std::size_t size() const { return jobs_.size(); }
private:
    bool transition(Id id, JobState from, JobState to) {
        auto it = jobs_.find(id);
        if (it == jobs_.end() || it->second != from) return false;
        it->second = to;
        return true;
    }
    std::size_t capacity_;
    Id next_ = 1;
    std::map<Id, JobState> jobs_;
};
}
