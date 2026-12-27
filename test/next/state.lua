-- Writes the state of the game when play starts and after each turn, in the form
-- that test/host/replay.c reads, to SCR_STATE_OUT. The program writes `patience`
-- at both moments: 0xF6, then 0x13.
local pinesy = ...
local map = {}
for l in io.lines(os.getenv("SCR_MAP")) do
    local n, a = l:match("^_(%S+)%s+= %$(%x+)")
    if n then map[n] = tonumber(a, 16) end
end
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = assert(io.open(os.getenv("SCR_STATE_OUT"), "w"))
local function hex(a, n)
    local t = {}
    for i = a, a + n - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(i)) end
    return table.concat(t)
end
local names = { [0xF6] = "start", [0x13] = "turn" }
state_tap = mem:install_write_tap(map.patience, map.patience, "patience", function(a, d)
    if names[d] and (d ~= 0x13 or started) then
        started = true
        local seed = mem:read_u16(map.seed)
        out:write(string.format("%s %.3f %s %s %02xfd%04x\n", names[d], manager.machine.time:as_double(),
            hex(map.v, 0xe94), hex(map.texts, 241), mem:read_u8(map.seed_time), seed))
        out:flush()
    end
end)
