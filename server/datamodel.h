#pragma once
#include <cstdint>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <limits>
namespace rcc {
class DataModel {
public:
    using Id=std::uint64_t;
    enum class Kind { root, folder, model, part };
    struct Instance {
        Id id;
        Kind kind;
        std::string name;
        std::optional<Id> parent;
    };
    explicit DataModel(std::size_t capacity):capacity_(capacity ? capacity : 1) {
        nodes_.emplace(1,Instance{1,Kind::root,"DataModel",{}});
    }
    Id root() const { return 1; }
    std::size_t size() const { return nodes_.size(); }
    std::optional<Instance> get(Id id) const {
        auto it=nodes_.find(id);
        if(it==nodes_.end()) return {};
        return it->second;
    }
    std::optional<Id> create(Kind kind,std::string_view name,Id parent) {
        if ((kind!=Kind::folder && kind!=Kind::model && kind!=Kind::part) ||
            name.empty() || name.size()>128 || name.find('\0')!=std::string_view::npos ||
            nodes_.size()>=capacity_ || !nodes_.contains(parent) ||
            next_==std::numeric_limits<Id>::max()) return {};
        auto id=next_;
        nodes_.emplace(id,Instance{id,kind,std::string(name),parent});
        ++next_;
        return id;
    }
private:
    std::size_t capacity_;
    Id next_=2;
    std::map<Id,Instance> nodes_;
};
}
