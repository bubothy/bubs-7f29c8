#pragma once
#include <cstdint>
#include <cstddef>
#include <map>
#include <optional>
#include <limits>
#include "runtime.h"
#include "datamodel.h"
namespace rcc {
enum class JobState { created, running, stopped, failed };
class JobManager {
public:
    using Id = std::uint64_t;
    struct Stats {
        std::size_t created=0, running=0, stopped=0, failed=0;
        std::uint64_t executions=0, errors=0;
        std::size_t largestObservedVmPeak=0;
    };
    Stats stats() const {
        auto s = totals_;
        for (const auto& [id, record] : jobs_) {
            switch (record.state) {
                case JobState::created: ++s.created; break;
                case JobState::running: ++s.running; break;
                case JobState::stopped: ++s.stopped; break;
                case JobState::failed: ++s.failed; break;
            }
        }
        return s;
    }
    explicit JobManager(std::size_t capacity, std::size_t worldCapacity=1024) : capacity_(capacity), worldCapacity_(worldCapacity) {}
    std::optional<Id> create() {
        if (closed_ || jobs_.size() >= capacity_ || next_ == std::numeric_limits<Id>::max()) return {};
        const auto id = next_;
        jobs_.try_emplace(id);
        ++next_;
        return id;
    }
    std::optional<JobState> state(Id id) const {
        auto it = jobs_.find(id);
        if (it == jobs_.end()) return {};
        return it->second.state;
    }
    bool start(Id id) {
        auto it = jobs_.find(id);
        if (closed_ || it == jobs_.end() || it->second.state != JobState::created) return false;
        auto world = std::make_unique<DataModel>(worldCapacity_);
        auto vm = std::make_unique<RuntimeSession>(Config{}, world.get());
        it->second.world = std::move(world);
        it->second.vm = std::move(vm);
        it->second.state = JobState::running;
        return true;
    }
    DataModel* world(Id id) {
        auto it=jobs_.find(id);
        if(it==jobs_.end() || it->second.state!=JobState::running) return nullptr;
        return it->second.world.get();
    }
    std::optional<ExecutionResult> execute(Id id, const char* source) {
        auto it = jobs_.find(id);
        if (it == jobs_.end() || it->second.state != JobState::running) return {};
        auto result = it->second.vm->execute(source);
        ++totals_.executions;
        if (result.peakBytes > totals_.largestObservedVmPeak) totals_.largestObservedVmPeak = result.peakBytes;
        if (result.status != 0 || !result.accountingOk) {
            ++totals_.errors;
            if (!finish(id, false)) result.accountingOk = false;
        }
        return result;
    }
    // Trusted host delivery between dispatches; same retirement rules as execute.
    std::optional<ExecutionResult> emit(Id id, double value) {
        auto it = jobs_.find(id);
        if (it == jobs_.end() || it->second.state != JobState::running) return {};
        auto result = it->second.vm->emit(value);
        ++totals_.executions;
        if (result.peakBytes > totals_.largestObservedVmPeak) totals_.largestObservedVmPeak = result.peakBytes;
        if (result.status != 0 || !result.accountingOk) {
            ++totals_.errors;
            if (!finish(id, false)) result.accountingOk = false;
        }
        return result;
    }
    bool addPlayer(Id job,std::uint64_t userId,std::string_view name) {
        auto* w=world(job);
        if(!w) return false;
        auto id=w->addPlayer(userId,name);
        return id && deliverPlayer(job,*id,false);
    }
    bool removePlayer(Id job,std::uint64_t userId) {
        auto* w=world(job);
        if(!w) return false;
        auto id=w->playerByUserId(userId);
        if(!id || !deliverPlayer(job,*id,true)) return false;
        return w->removePlayer(userId);
    }
    // Host-only coroutine dispatch; admission errors do not retire a healthy job.
    std::optional<ExecutionResult> resumeCoroutine(Id id, std::uint64_t coroutineId, const char* source = nullptr) {
        auto it=jobs_.find(id);
        if(it==jobs_.end() || it->second.state!=JobState::running || coroutineId==0) return {};
        auto result=it->second.vm->resumeCoroutineById(coroutineId,source);
        if(result.category=="invalid_coroutine_state" || result.category=="coroutine_capacity") return result;
        ++totals_.executions;
        if(result.peakBytes>totals_.largestObservedVmPeak) totals_.largestObservedVmPeak=result.peakBytes;
        if((result.status!=0 && result.category!="yielded") || !result.accountingOk) {
            ++totals_.errors;
            if(!finish(id,false)) result.accountingOk=false;
        }
        return result;
    }
    std::optional<std::uint64_t> coroutineGeneration(Id id, std::uint64_t coroutine) const {
        auto it=jobs_.find(id);
        if(it==jobs_.end() || it->second.state!=JobState::running) return {};
        return it->second.vm->coroutineGeneration(coroutine);
    }
    bool finish(Id id, bool success) {
        auto it = jobs_.find(id);
        if (it == jobs_.end() || it->second.state != JobState::running) return false;
        const bool clean = it->second.vm->close();
        it->second.vm.reset();
        it->second.world.reset();
        it->second.state = success && clean ? JobState::stopped : JobState::failed;
        return clean;
    }
    bool remove(Id id) {
        auto s = state(id);
        if (!s || *s == JobState::running) return false;
        return jobs_.erase(id) == 1;
    }
    bool shutdown() {
        if (closed_) return shutdownOk_;
        closed_ = true;
        for (auto& [id, record] : jobs_) {
            if (record.state == JobState::running) {
                if (!finish(id, true)) shutdownOk_ = false;
            } else if (record.state == JobState::created) {
                record.state = JobState::stopped;
            }
        }
        return shutdownOk_;
    }
    bool closed() const { return closed_; }
    std::size_t size() const { return jobs_.size(); }
private:
    bool deliverPlayer(Id job,std::uint64_t id,bool removing) {
        auto result=jobs_.at(job).vm->emitPlayer(id,removing);
        ++totals_.executions;
        if(result.peakBytes>totals_.largestObservedVmPeak) totals_.largestObservedVmPeak=result.peakBytes;
        if(result.status!=0 || !result.accountingOk) {
            ++totals_.errors;
            finish(job,false);
            return false;
        }
        return true;
    }
    struct Record { JobState state = JobState::created; std::unique_ptr<DataModel> world; std::unique_ptr<RuntimeSession> vm; };
    Stats totals_;
    std::size_t capacity_;
    std::size_t worldCapacity_;
    bool closed_ = false;
    bool shutdownOk_ = true;
    Id next_ = 1;
    std::map<Id, Record> jobs_;
};
}
