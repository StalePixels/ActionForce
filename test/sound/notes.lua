-- Writes the notes of the tune in each frame to FORCE_EDGES: both waves, both levels, and if
-- the drums are on. FORCE_MAP is the link map, or empty for the original on a Spectrum.
-- FORCE_KEYS as in edges.lua.
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local out, at, keys, plan = io.open(os.getenv("FORCE_EDGES"), "w"), {}, {}, {}
local map = os.getenv("FORCE_MAP") or ""
if map ~= "" then
    for l in io.lines(map) do
        local n, a = l:match("^([%w_]+)%s+= %$(%x+) ;.*tune%.asm")
        if n then at[n:gsub("^tune_asm_", "")] = tonumber(a, 16) end
    end
end
for _, p in pairs(m.ioport.ports) do for n, f in pairs(p.fields) do keys[n] = f end end
for k, a in os.getenv("FORCE_KEYS"):gmatch("(%w):([%d.]+)") do plan[#plan + 1] = { k, tonumber(a) } end
local r = function(a) return mem:read_u8(a) end
B = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    for _, p in ipairs(plan) do for n, f in pairs(keys) do if n:sub(1, 2) == p[1] .. " " then
        if t >= p[2] and t < p[2] + 0.3 then f:set_value(t < p[2] + 0.2 and 1 or 0) end end end end
    if map == "" then
        out:write(string.format("%d %d %d %d %d\n", r(0xA846), r(0xA848), r(0xA827), r(0xA829), r(0xA964) == 0 and 1 or 0))
    elseif t > 12 and r(at.tune_on) == 1 then
        out:write(string.format("%d %d %d %d %d\n", r(at.low + 5), r(at.low + 7), r(at.high + 5), r(at.high + 7), r(at.drums)))
    end
end)
