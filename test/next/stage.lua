-- A probe that sets up a scene and looks at the screen. FORCE_STAGE has steps, with semicolons
-- between them. T is in seconds from the power, or from the start of a level with a + in front:
--   0 level N            a game starts with level N
--   T poke NAME+OFFSET VALUE     a byte of a variable, by its name in the link map
--   T at X Y             the man: the window's left edge in the level, and his height, in pixels
--   T jeep X             the jeep is X pixels on
--   T print NAME+OFFSET COUNT    some bytes of a variable, to the log
--   T down KEY    T up KEY    T tap KEY
--   T sixty              60 Hz. The game looks once, at its start
--   T film SECONDS       the pixels of the window in each frame go to FORCE_FILM
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local screen = m.screens[":screen"] or select(2, next(m.screens))
local at, keys, steps = {}, {}, {}
for l in io.lines(os.getenv("FORCE_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
for _, p in pairs(m.ioport.ports) do for n, f in pairs(p.fields) do keys[n] = f end end
local function key(k, v)
    for n, f in pairs(keys) do
        if n:lower() == k:lower() or n:lower():match("^" .. k:lower() .. "%s") then f:set_value(v) end
    end
end
for s in os.getenv("FORCE_STAGE"):gmatch("[^;]+") do
    local w = {}
    for x in s:gmatch("%S+") do w[#w + 1] = x end
    if w[1] then w.rel = w[1]:sub(1, 1) == "+"; w.t = tonumber(w[1]); steps[#steps + 1] = w end
end
local function where(x)
    local n, o = x:match("^([%w_]+)%+?(%d*)$")
    return at[n] + (tonumber(o) or 0)
end
local function put16(a, v) mem:write_u8(a, v & 255) mem:write_u8(a + 1, v >> 8) end
local want, began, filming, ups, film = nil, nil, 0, {}, nil
TAP = mem:install_write_tap(at.level, at.level, "level", function(o, d)
    if want and d == 1 and m.time:as_double() > 12 then d = want want = nil return d end end)
local function run(w, t)
    local v = tonumber(w[3])
    if w[2] == "level" then want = v
    elseif w[2] == "poke" then mem:write_u8(where(w[3]), tonumber(w[4]))
    elseif w[2] == "at" then put16(at.man_x, v) put16(at.man_y, tonumber(w[4]))
    elseif w[2] == "jeep" then put16(at.jeep_x, v)
    elseif w[2] == "print" then
        local o = {}
        for i = 0, tonumber(w[4]) - 1 do o[#o + 1] = string.format("%02x", mem:read_u8(where(w[3]) + i)) end
        print("harness: stage " .. w[1] .. " " .. w[3] .. " " .. table.concat(o, " "))
    elseif w[2] == "down" then key(w[3], 1) print(string.format("harness: stage %.3f down %s", t, w[3]))
    elseif w[2] == "up" then key(w[3], 0)
    elseif w[2] == "tap" then key(w[3], 1) ups[#ups + 1] = { t + 0.2, w[3] }
    elseif w[2] == "film" then filming = t + v film = io.open(os.getenv("FORCE_FILM"), "wb")
    elseif w[2] == "sixty" then
        io_space:write_u8(0x243B, 5) io_space:write_u8(0x253B, io_space:read_u8(0x253B) | 4)
    end
end
STAGE = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if not began and t > 12 and mem:read_u16(at.jeep_x) == 1 and mem:read_u8(at.lives) == 4 then
        began = t
        print(string.format("harness: stage the level begins at %.2f", t))
    end
    for i = #ups, 1, -1 do if t >= ups[i][1] then key(ups[i][2], 0) table.remove(ups, i) end end
    for i = 1, #steps do
        local w = steps[i]
        if not w.done and (w.rel and began and t >= began + w.t or not w.rel and t >= w.t) then w.done = true run(w, t) end
    end
    if film then
        if t < filming then
            local px, wide = screen:pixels()
            film:write(string.pack("<dI4I4", t, wide, #px), px)
        else film:close() film = nil end
    end
end)
