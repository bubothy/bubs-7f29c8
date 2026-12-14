#pragma once
namespace rcc {
inline constexpr const char* taskDispatchSource=R"LUA(
local entries = {}
local count = 0
local tick = 0
local running = nil
local nextId = 0
local function ticks(seconds)
    assert(type(seconds) == "number" and seconds >= 0 and seconds <= 3600, "invalid delay")
    return math.max(1, math.ceil(seconds * 60))
end
local function schedule(seconds, callback, ...)
    local delay = ticks(seconds)
    assert(type(callback) == "function", "expected function")
    assert(count < 128, "task capacity")
    assert(nextId < 2147483647, "task ID exhausted")
    nextId += 1
    local args = table.pack(...)
    local thread = coroutine.create(function()
        callback(table.unpack(args, 1, args.n))
    end)
    entries[nextId] = {thread=thread, due=tick+delay}
    count += 1
    return nextId
end
local function cancel(id)
    if id == running or entries[id] == nil then return false end
    entries[id] = nil
    count -= 1
    return true
end
local function wait(seconds)
    assert(running ~= nil and coroutine.running() == entries[running].thread, "wait requires scheduled task")
    return coroutine.yield(ticks(seconds or 0))
end
local function advance()
    tick += 1
    local ready = {}
    for id, entry in pairs(entries) do
        if entry.due <= tick then table.insert(ready,id) end
    end
    table.sort(ready)
    for _, id in ipairs(ready) do
        local entry = entries[id]
        if entry then
            running = id
            local ok, delay = coroutine.resume(entry.thread, 1/60)
            running = nil
            if not ok then
                cancel(id)
                error(delay,0)
            elseif coroutine.status(entry.thread) == "dead" then
                cancel(id)
            else
                assert(type(delay) == "number" and delay >= 1 and delay <= 216000 and delay % 1 == 0, "invalid task yield")
                entry.due = tick + delay
            end
        end
    end
end
local public = table.freeze({
    spawn=function(fn, ...) return schedule(0,fn,...) end,
    defer=function(fn, ...) return schedule(0,fn,...) end,
    delay=schedule, wait=wait, cancel=cancel
})
return public, advance
)LUA";
}
