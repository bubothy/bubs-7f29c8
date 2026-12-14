#pragma once
#include <cstdint>
#include <cstddef>
#include <map>
#include <vector>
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
    std::vector<Id> children(Id parent) const {
        std::vector<Id> out;
        if (!nodes_.contains(parent)) return out;
        for (const auto& [id,node]:nodes_) if (node.parent==parent) out.push_back(id);
        return out;
    }
    bool isDescendantOf(Id id, Id ancestor) const {
        auto it=nodes_.find(id);
        while (it!=nodes_.end() && it->second.parent) {
            auto parent=*it->second.parent;
            if (parent==ancestor) return true;
            it=nodes_.find(parent);
        }
        return false;
    }
    std::vector<Id> descendants(Id parent) const {
        std::vector<Id> out;
        for (const auto& [id,node]:nodes_) if (isDescendantOf(id,parent)) out.push_back(id);
        return out;
    }
    std::optional<Id> findFirstChild(Id parent, std::string_view name) const {
        if (!nodes_.contains(parent)) return {};
        for (const auto& [id,node]:nodes_) if (node.parent==parent && node.name==name) return id;
        return {};
    }
    bool setParent(Id id, Id parent) {
        auto it=nodes_.find(id);
        if (id==root() || id==parent || it==nodes_.end() || !nodes_.contains(parent) ||
            isDescendantOf(parent,id)) return false;
        it->second.parent=parent;
        return true;
    }
    bool destroy(Id id) {
        if (id==root() || !nodes_.contains(id)) return false;
        const auto subtree=descendants(id);
        for (auto child:subtree) nodes_.erase(child);
        nodes_.erase(id);
        return true;
    }
private:
    std::size_t capacity_;
    Id next_=2;
    std::map<Id,Instance> nodes_;
};
}
