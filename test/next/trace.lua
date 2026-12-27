-- Prints the CPU's place in each frame from SCR_FROM to SCR_TO seconds.
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local from, to = tonumber(os.getenv("SCR_FROM")), tonumber(os.getenv("SCR_TO"))
trace_sub = emu.add_machine_frame_notifier(function()
    local now = manager.machine.time:as_double()
    if now >= from and now <= to then
        local sp, t = cpu.state["SP"].value, {}
        for i = 0, 11 do t[#t + 1] = string.format("%04x", mem:read_u16((sp + 2 * i) & 0xffff)) end
        print(string.format("trace %.2f pc=%04x sp=%04x %s", now, cpu.state["PC"].value, sp, string.format("im%d iff%d i%02x ", cpu.state["IM"].value, cpu.state["IFF1"].value, cpu.state["I"].value) .. table.concat(t, " ")))
    end
end)
