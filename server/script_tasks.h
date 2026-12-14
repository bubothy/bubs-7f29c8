#pragma once
namespace rcc {
// Private VM-local callback registry. No public task API until host dispatch is wired.
inline constexpr const char* scriptTaskSource=R"LUA(
local entries = {}
local count = 0
local nextId = 1
local function register(callback)
    assert(type(callback) == "function", "expected function")
    assert(count < 128, "task capacity")
    assert(nextId <= 2147483647, "task ID exhausted")
    local id = nextId
    nextId += 1
    entries[id] = callback
    count += 1
    return id
end
local function take(id)
    local callback = entries[id]
    if callback ~= nil then
        entries[id] = nil
        count -= 1
    end
    return callback
end
return table.freeze({register=register, take=take, cancel=function(id)
    return take(id) ~= nil
end, pending=function() return count end})
)LUA";
}
