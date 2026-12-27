-- Prints main-memory variables at set times. SCR_PEEK: "TIME NAME LENGTH,..."
local pinesy = ...
local map = {}
for l in io.lines(os.getenv("SCR_MAP")) do
    local n, a = l:match("^_(%S+)%s+= %$(%x+)")
    if n then map[n] = tonumber(a, 16) end
end
local page = { [2] = 10, [3] = 11, [4] = 4, [5] = 5 }
local jobs = {}
for t, n, len in os.getenv("SCR_PEEK"):gmatch("([%d%.]+) (%S+) (%d+)") do jobs[#jobs + 1] = { tonumber(t), n, tonumber(len) } end
local cpu = manager.machine.devices[":maincpu"]
peek_sub = emu.add_machine_frame_notifier(function()
    local now = manager.machine.time:as_double()
    for _, j in ipairs(jobs) do
        if not j.done and now >= j[1] then
            j.done = true
            local a = map[j[2]] or tonumber(j[2], 16)
            local d = pinesy.ram_read(0x40000 + page[a >> 13] * 0x2000 + (a & 0x1fff), j[3])
            print(string.format("peek %.2f pc=%04x %s %04x: %s", now, cpu.state["PC"].value, j[2], a, (d:gsub(".", function(c) return string.format("%02x ", c:byte()) end))))
        end
    end
end)
