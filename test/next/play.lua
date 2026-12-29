-- Plays the game by itself.
--   SMASHTV_AT     frames of the pictures, "3000 3100"
--   SMASHTV_ROOM   the room to start in, or nothing. SMASHTV_ARENA3  1: in arena 3
--   SMASHTV_WEAK   1: every foe dies from one hit
--   SMASHTV_POKES  "FRAME:NAME+OFFSET=VALUE ...", all decimal but the name.
--                  A name can be x and an address, "x4D89"
--   SMASHTV_KEYS   "FRAME:KEY ...": holds a key for 12 frames. SPACE, ENTER, 0 to 9, A to Z
--   SMASHTV_BOT    1: walks and fires by chance from frame SMASHTV_FROM on
--   SMASHTV_TOUGH  1: the player does not die        SMASHTV_HZ  60: a display of 60 Hz
--   SMASHTV_STATES a file for the state after each pass: next/lockstep.py
--   SMASHTV_SPRITES a file for the things and the sprite memory: next/sprites.py
--   SMASHTV_LOG    a file for a line in each frame: see `log` below
if STARTED then return end
STARTED, FRAMES = true, 0
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_ = cpu.spaces["program"], cpu.spaces["io"]
local env = function(n) return os.getenv("SMASHTV_" .. n) or "" end
local num = function(n) return tonumber(env(n)) or 0 end
local sym = {}
for line in io.lines(os.getenv("SMASHTV_MAP")) do
    local n, a = line:match("^(_[%w_]+)%s+= %$(%x+) ; addr")
    if n then sym[n] = tonumber(a, 16) & 0xFFFF end
end
local W = sym._world
local field = {}                                -- places in world_t
for n, o in env("FIELDS"):gmatch("([%w_]+)=(%d+)") do field[n] = W + tonumber(o) end
local key = {}
for _, p in pairs(m.ioport.ports) do
    for n, f in pairs(p.fields) do
        local c = n:match("^(%w)%s") or n:match("^(%w)$")
        if c then key[c:upper()] = f end
        if n:lower():match("^space") then key.SPACE = f end
        if n:lower():match("^enter") then key.ENTER = f end
        if n:lower():match("^caps shift") then key.CAPS = f end
    end
end
local at, press, release, pokes = {}, {}, {}, {}
for v in env("AT"):gmatch("%d+") do at[tonumber(v)] = true end
for f, k in env("KEYS"):gmatch("(%d+):(%w+)") do
    f = tonumber(f)
    press[f] = press[f] or {}; table.insert(press[f], k)
    release[f + 12] = release[f + 12] or {}; table.insert(release[f + 12], k)
end
for f, n, o, v in env("POKES"):gmatch("(%d+):([%w_]+)%+(%d+)=(%d+)") do
    f = tonumber(f)
    pokes[f] = pokes[f] or {}
    table.insert(pokes[f], { (field[n] or sym["_" .. n] or tonumber(n:sub(2), 16)) + tonumber(o), tonumber(v) })
end
math.randomseed(num("SEED"))
local log = env("LOG") ~= "" and assert(io.open(env("LOG"), "w"))
local held = {}
local sprites = env("SPRITES") ~= "" and assert(io.open(env("SPRITES"), "wb"))
local states, was = env("STATES") ~= "" and assert(io.open(env("STATES"), "wb")), nil
local function b(a) return mem:read_u8(a) end
-- the time of the work of a pass: from the keys to the end of the rules, and to the end of the lists
local t0, t1, rules, lists, longest, works = nil, nil, 0, 0, 0, 0
TAP1 = mem:install_write_tap(sym._keys, sym._keys, "keys", function() t0 = emu.time() end)
TAP2 = mem:install_write_tap(field.tick, field.tick, "tick", function() t1 = emu.time() end)
TAP3 = mem:install_write_tap(sym._set_next, sym._set_next, "ready", function(_, v)
    if v ~= 255 and t0 and t1 and t1 > t0 and FRAMES > num("FROM") + 50 then
        local t = emu.time()
        rules, lists, works, longest = rules + t1 - t0, lists + t - t1, works + 1, math.max(longest, t - t0)
    end
    t0 = nil
end)
STOP = emu.add_machine_stop_notifier(function()
    if works > 0 then print(string.format("work of a pass: rules %.1f ms, lists %.1f ms, longest %.1f ms, %d passes", rules / works * 1000, lists / works * 1000, longest * 1000, works)) end
end)
N = emu.add_machine_frame_notifier(function()
    FRAMES = FRAMES + 1
    if num("HZ") == 60 and FRAMES >= 300 and FRAMES <= 440 and FRAMES % 10 == 0 then     -- after NextZXOS, before the game looks
        local chosen = io_:read_u8(0x243B)
        io_:write_u8(0x243B, 5)
        io_:write_u8(0x253B, io_:read_u8(0x253B) | 4)
        io_:write_u8(0x243B, chosen)
    end
    if FRAMES == 1000 then
        io_:write_u8(0x243B, 5)
        print(string.format("NextReg 5 is %02x, slow %d, %.2f frames in a second", io_:read_u8(0x253B), b(sym._slow), m.screens[":screen"].refresh))
    end
    for _, k in ipairs(press[FRAMES] or {}) do key[k]:set_value(1) end
    for _, k in ipairs(release[FRAMES] or {}) do key[k]:set_value(0) end
    if num("BOT") == 1 and FRAMES >= num("FROM") and FRAMES % 10 == 0 then
        for _, k in ipairs(held) do key[k]:set_value(0) end
        held = { }
        if math.random() < .8 then table.insert(held, "SPACE") end
        for _, k in ipairs({ "O", "P", "Q", "A" }) do if math.random() < .35 then table.insert(held, k) end end
        for _, k in ipairs(held) do key[k]:set_value(1) end
    end
    if num("TOUGH") == 1 and FRAMES > num("FROM") then
        mem:write_u8(field.dead, 0); mem:write_u8(field.shield, 90)
    end
    for _, p in ipairs(pokes[FRAMES] or {}) do mem:write_u8(p[1], p[2]) end
    local room = env("ROOM") ~= "" and tonumber(env("ROOM"))
    if room and FRAMES == 1100 then                 -- room 3, the first one, is that room now
        for i = 0, 1 do mem:write_u8(0x4D17 + 6 + i, b(0x4D17 + 2 * room + i)) end
    end
    if room and FRAMES > 1100 and b(field.room) == 3 and b(field.lives) > 0 then
        mem:write_u8(field.room, room); mem:write_u8(field.arena3, num("ARENA3"))
        mem:write_u8(field.second, 0)
    end
    if num("WEAK") == 1 and FRAMES > num("FROM") then       -- every foe takes one hit
        for i = 0, 31 do
            local t = sym._things + 13 * i
            if b(t) == 3 then mem:write_u8(t + 4, 1) end
        end
    end
    if log then
        log:write(string.format("%d room %d alive %d late %d lives %d score %d x %d y %d dead %d frames %d tick %d\n", FRAMES, b(field.room), b(field.alive),
            sym._late and sym._late < 0xC000 and b(sym._late) or -1, b(field.lives), b(W) + 256 * b(W + 1), b(field.x), b(field.y), b(field.dead), b(sym._frames), b(field.tick)))
    end
    -- the pass that shows is the last one of the rules, and the next one has not begun
    local still = b(sym._show_on) == 1 and b(sym._set_next) == 255 and b(sym._set_step) == 0
    if states and still and FRAMES > num("FROM") and b(field.tick) ~= was then
        was = b(field.tick)
        states:write(mem:read_range(W, W + num("WORLD") - 1, 8), mem:read_range(sym._things, sym._things + 571, 8), string.char(b(sym._keys), b(sym._event)))
    end
    if sprites and still and FRAMES > num("FROM") + 100 then
        local function share(n, k) local s, t = m.memory.shares[n], {}; for i = 0, k - 1 do t[#t + 1] = string.char(s:read_u8(i)) end; return table.concat(t) end
        sprites:write(string.char(b(field.man), b(field.look), b(field.x), b(field.y), b(field.dead), b(field.shield), b(field.spin), 0),
            mem:read_range(sym._shown, sym._shown + 175, 8), share(":sprites:attr_ram", 1024), share(":sprites:pattern_ram", 16384))
    end
    if at[FRAMES] then m.video:snapshot() end
end)
