-- Runs the original on a +3 in MAME. SCR_OUT is the folder for the output,
-- SCR_KEYS a list "SECOND KEY[ KEY...]" separated by commas, SCR_DUMPS a list of
-- seconds at which all RAM and the state of the CPU are written.
local OUT = os.getenv("SCR_OUT")
local m = manager.machine
local cpu = m.devices[":maincpu"]
local log = assert(io.open(OUT .. "/log.txt", "w"))
local fields = {}
for _, p in pairs(m.ioport.ports) do
    -- A letter or digit is known by its own character, others by their name.
    for n, f in pairs(p.fields) do fields[n:match("^(%w) ") or n] = f end
end
if os.getenv("SCR_FIELDS") then for n in pairs(fields) do log:write("FIELD ", n, "\n") end end
local events = {}
for at, k in (os.getenv("SCR_KEYS") or ""):gmatch("([%d%.]+) ([^,]+)") do
    events[#events + 1] = { tonumber(at), k }
end
local dumps = {}
for at in (os.getenv("SCR_DUMPS") or ""):gmatch("[%d%.]+") do dumps[#dumps + 1] = tonumber(at) end
local p7, p1 = 0, 0
local io_space = cpu.spaces["io"]
tap = io_space:install_write_tap(0, 0xffff, "ports", function(a, v)
    if a & 0xc002 == 0x4000 then p7 = v elseif a & 0xf002 == 0x1000 then p1 = v end
end)
-- SCR_STATE: the state of the game when play starts and after each turn, as hex:
-- the variables, the text buffers and the seeds.
if os.getenv("SCR_STATE") then
    local mem, st = cpu.spaces["program"], assert(io.open(OUT .. "/state.txt", "w"))
    local names = { [0x8c69] = "start", [0x8c82] = "turn", [0x8cbd] = "over" }
    local function hex(a, n)
        local t = {}
        for i = a, a + n - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(i)) end
        return table.concat(t)
    end
    turns = mem:install_read_tap(0x8c69, 0x8cbd, "turns", function(a, d)
        if names[a] and cpu.state["PC"].value == a and p7 & 7 == 0 then
            st:write(names[a], " ", string.format("%.3f ", m.time:as_double()), hex(0xada0, 0xe94), " ", hex(0xca2e, 241), " ", hex(0x7341, 4), "\n")
            st:flush()
            if a == 0x8cbd then m:exit() end
        end
    end)
end
local held = {}
sub = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    for n, e in ipairs(events) do
        if not e.done and t >= e[1] then
            e.done = true
            for k in e[2]:gmatch("[^+]+") do
                local f = fields[k]
                if f then f:set_value(1); held[#held + 1] = { f, t + (tonumber(os.getenv("SCR_HOLD")) or 0.2) } else log:write("no key ", k, "\n") end
            end
        end
    end
    for i = #held, 1, -1 do
        if t >= held[i][2] then held[i][1]:clear_value(); table.remove(held, i) end
    end
    for _, d in ipairs(dumps) do
        if not dumps[-d] and t >= d then
            dumps[-d] = true
            local ram = m.devices[":ram"]
            local item
            for n, i in pairs(ram.items) do if n:match("pointer") then item = emu.item(i) end end
            local f = io.open(string.format("%s/ram-%g.bin", OUT, d), "wb")
            f:write(item:read_block(0, 131072)); f:close()
            log:write(string.format("%g pc=%04x sp=%04x i=%02x im=%d 7ffd=%02x 1ffd=%02x\n", d, cpu.state["PC"].value,
                cpu.state["SP"].value, cpu.state["I"].value, cpu.state["IM"].value, p7, p1))
            log:flush()
        end
    end
end)
