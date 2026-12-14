#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <vector>
#include <limits>
#include <optional>
namespace rcc {
class Signal {
public:
    using Id=std::uint64_t;
    using Callback=std::function<void(double)>;
    explicit Signal(std::size_t capacity=128):capacity_(capacity){}
    Signal(const Signal&)=delete;
    Signal& operator=(const Signal&)=delete;
    std::optional<Id> connect(Callback callback){
        if(closed_||!callback||slots_.size()>=capacity_||next_==std::numeric_limits<Id>::max()) return {};
        auto id=next_++;
        slots_.emplace(id,std::make_shared<Callback>(std::move(callback)));
        return id;
    }
    bool disconnect(Id id){return slots_.erase(id)!=0;}
    bool connected(Id id) const{return slots_.contains(id);}
    std::size_t size() const{return slots_.size();}
    void close(){closed_=true;slots_.clear();}
    // Single-threaded; nested emission rejected. Owner must outlive dispatch.
    bool emit(double value){
        if(closed_||emitting_) return false;
        emitting_=true;
        struct Reset {bool& flag; ~Reset(){flag=false;}} reset{emitting_};
        std::vector<Id> snapshot;
        for(const auto& [id,callback]:slots_) snapshot.push_back(id);
        for(auto id:snapshot){
            auto it=slots_.find(id);
            if(it!=slots_.end()){auto callback=it->second;(*callback)(value);}
        }
        return true;
    }
private:
    std::size_t capacity_;
    Id next_=1;
    bool closed_=false,emitting_=false;
    std::map<Id,std::shared_ptr<Callback>> slots_;
};
}
