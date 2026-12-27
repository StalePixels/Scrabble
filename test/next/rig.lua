-- SCR_RIG is a list "SECONDS RACK,...". At each time, the player whose turn it is
-- gets that rack, in the turn's copy and in the record. _ is a blank,
-- and - is no tile. With a - in it, the bag is empty too.
local map = {}
for l in io.lines(os.getenv("SCR_MAP")) do
    local n, a = l:match("^_(%S+)%s+= %$(%x+)")
    if n then map[n] = tonumber(a, 16) end
end
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local jobs = {}
for t, rack in os.getenv("SCR_RIG"):gmatch("([%d%.]+) (%S%S%S%S%S%S%S)") do jobs[#jobs + 1] = { tonumber(t), rack } end
rig_sub = emu.add_machine_frame_notifier(function()
    for _, j in ipairs(jobs) do
        if not j.done and manager.machine.time:as_double() >= j[1] then
            j.done = true
            local player = mem:read_u8(map.v + 0xadab - 0xada0)
            local count = #j[2]:gsub("-", "")
            mem:write_u8(map.v + 0xadae - 0xada0, count)
            mem:write_u8(map.v + 0xadcb + 13 * player + 2 - 0xada0, count)
            if count < 7 then mem:write_u8(map.v + 0xb2a6 - 0xada0, 0) end
            for i = 1, 7 do
                local c = ({ _ = 32, ["-"] = 0 })[j[2]:sub(i, i)] or j[2]:byte(i)
                mem:write_u8(map.v + 0xadaf - 0xada0 + i - 1, c)
                mem:write_u8(map.v + 0xadcb + 13 * player + 3 - 0xada0 + i - 1, c)
            end
        end
    end
end)
