#pragma once
namespace rcc {
inline constexpr char scriptSignalSource[]=R"LUA(
local function new()
    local slots = {}
    local count, nextId = 0, 0
    local closed, emitting = false, false
    local signal = {}
    function signal:Connect(callback)
        assert(self == signal and not closed and type(callback) == "function", "invalid connection")
        assert(count < 128 and nextId < 9007199254740991, "connection limit")
        nextId += 1
        local id = nextId
        slots[id] = callback
        count += 1
        local connection = {}
        function connection:Disconnect()
            assert(self == connection, "invalid receiver")
            if slots[id] then slots[id] = nil; count -= 1 end
        end
        function connection:IsConnected()
            assert(self == connection, "invalid receiver")
            return slots[id] ~= nil
        end
        return table.freeze(connection)
    end
    function signal:Fire(value)
        assert(self == signal and not closed and not emitting, "invalid emission")
        assert(type(value) == "number" and value == value and math.abs(value) < math.huge, "finite number required")
        local ids = {}
        for id in pairs(slots) do table.insert(ids,id) end
        table.sort(ids)
        emitting = true
        for _,id in ipairs(ids) do
            local callback = slots[id]
            if callback then
                local ok, err = pcall(callback,value)
                if not ok then emitting = false; error(err,0) end
            end
        end
        emitting = false
    end
    function signal:Destroy()
        assert(self == signal, "invalid receiver")
        closed = true
        table.clear(slots)
        count = 0
    end
    return table.freeze(signal)
end
return table.freeze({new = new})
)LUA";
}
