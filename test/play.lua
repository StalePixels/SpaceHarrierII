-- Drives the program through its keys and writes what its variables say, once a second, to
-- play.txt, and snapshots at the times in SH2_SNAPS.
--   SH2_PLAN    lines "TIME KEYS": from that time on, in seconds after the title is there,
--               the keys are down. Keys are the names
--               below, with a comma between them, or - for none
--   SH2_WATCH   variables with a space between them: each change goes to watch.txt
--   SH2_HZ      60 sets the machine to 60 Hz before the program starts
--   SH2_POKES   lua code for each frame, with t, V(name, offset), poke(name, offset, byte)
local pinesy = ...
PINESY = pinesy
function pinesy.nr(r) local io = manager.machine.devices[":maincpu"].spaces["io"] return 0 end
local machine = manager.machine
local mem = machine.devices[":maincpu"].spaces["program"]
local cpu = machine.devices[":maincpu"]
local addr = {}
for l in io.lines(os.getenv("SH2_MAP")) do
  local n, a = l:match("^_([%w_]+)%s*= %$(%x+) ; addr")
  if n and not addr[n] then addr[n] = tonumber(a, 16) end
end
function V(n, o) return mem:read_u8(assert(addr[n], n) + (o or 0)) end
function W(n, o) return V(n, o) + 256 * V(n, (o or 0) + 1) end
dofile(os.getenv("SH2_OFFSETS"))
function poke(n, o, b) mem:write_u8(assert(addr[n], n) + o, b) end
local keys = { left = {0, 0x02}, right = {0, 0x04}, c = {0, 0x08}, s = {1, 0x02}, q = {2, 0x01}, r = {2, 0x08},
  up = {5, 0x02}, p = {5, 0x01}, down = {6, 0x04}, fire = {7, 0x01}, n1 = {3, 0x01}, n2 = {3, 0x02}, n3 = {3, 0x04}, n4 = {3, 0x08}, n5 = {3, 0x10},
  n6 = {4, 0x10}, n7 = {4, 0x08}, n8 = {4, 0x04}, n9 = {4, 0x02}, n0 = {4, 0x01} }
local function field(k)
  for _, f in pairs(machine.ioport.ports[":LINE" .. k[1]].fields) do if f.mask == k[2] then return f end end
end
local plan, at, held, title = {}, 1, {}, nil
local hz, nextregs = os.getenv("SH2_HZ") == "60", machine.devices[":regs_map"].spaces["program"]
local watch, watched = os.getenv("SH2_WATCH") and {}, nil
if watch then
  watched = io.open("watch.txt", "w")
  for n in os.getenv("SH2_WATCH"):gmatch("%S+") do watch[n] = -1 end
end
for t, k in (os.getenv("SH2_PLAN") or ""):gmatch("([%d.]+) ([%w,-]+)") do plan[#plan + 1] = {tonumber(t), k} end
local snaps = {}
for t in (os.getenv("SH2_SNAPS") or ""):gmatch("[%d.]+") do snaps[#snaps + 1] = tonumber(t) end
local pokes = os.getenv("SH2_POKES") and assert(load("local t = ... " .. os.getenv("SH2_POKES")))
-- SH2_AUTO: random keys through keys_forced, and always 50 lives. Then tour.txt has the
-- frames that pictures took, the most sprites and tiles, and the stages that were seen
local auto, forced, until_ = os.getenv("SH2_AUTO"), 0, 0
if auto then math.randomseed(tonumber(auto)) end
local seen, lates, most, lost, last_picture, stages = {}, {}, {0, 0}, 0, -1, ""
-- SH2_STAGE: the choice, 0 to 11. SH2_RECORD: soon after the start, the record of the stage
-- table to go to: the boss of the moment counts as gone
local lives, ended = tonumber(os.getenv("SH2_LIVES") or 50), false
local choice, record, began, jumps = tonumber(os.getenv("SH2_STAGE") or 0), tonumber(os.getenv("SH2_RECORD") or ""), nil, 0
local story = os.getenv("SH2_STORY")
local function menus(t)
  if W("pictures_drawn") < 20 then return end
  began = began or t
  local s, f = t - began, field(keys.s)
  local fire = field(keys.fire)
  poke("front_choice", 0, choice)
  if s < 0.4 then f:set_value(1) else f:clear_value() end
  if s > 1.5 and s % 1 < 0.3 then fire:set_value(1) else fire:clear_value() end
end
local snapped = {}
local function drive(t)
  if W("passes_done") == 0 then return menus(t) end
  field(keys.fire):clear_value()
  if V("world", world_over) ~= 0 or V("world", world_lives) == 0 then
    -- the letters of a name: press and let go
    poke("keys_forced", 0, t % 1 < 0.3 and ({16, 1, 1, 16, 2})[math.floor(t) % 5 + 1] or 0)
    if not ended then
      ended = true
      for _, n in ipairs({1, 7, 12, 16, 24, 40, 50}) do snaps[#snaps + 1] = t + n end
      table.sort(snaps)
    end
    return
  end
  if record and (jumps == 0 or story and jumps == 1 and V("world", world_stage) == 26)
     and W("passes_done") > 40 and V("world", world_change) == 0 then
    jumps = jumps + 1
    poke("world", world_chosen, 0) poke("world", world_stage, record + jumps - 2) poke("world", world_boss, 5)
    poke("world", world_boss_here, 1) poke("things", 10 * thing_bytes, 0)
  end
  if W("passes_done") > 30 then poke("world", world_lives, lives) end
  if lives == 1 then poke("world", world_score + 1, 9) end
  if t > until_ then
    until_ = t + 0.1 + math.random() * 0.9
    forced = ({0, 1, 2, 4, 8, 5, 6, 9, 10, 0})[math.random(10)] + (math.random() < 0.8 and 16 or 0)
  end
  poke("keys_forced", 0, forced)
  local p = W("pictures_drawn")
  if p ~= last_picture then
    last_picture = p
    local l = V("late") lates[l] = (lates[l] or 0) + 1
    most[1] = math.max(most[1], V("sprites_shown")) most[2] = math.max(most[2], V("tiles_shown")) lost = lost + V("sprites_missed")
  end
  local s = V("world", world_stage)
  if not seen[s] then
    seen[s] = true
    stages = stages .. " " .. s
    snaps[#snaps + 1] = t + 14 snaps[#snaps + 1] = t + 22
    table.sort(snaps)
  end
  local f = io.open("tour.txt", "w")
  f:write("stages" .. stages .. "\nframes for a picture:")
  for i = 0, 30 do if lates[i] then f:write(string.format(" %d:%d", i, lates[i])) end end
  f:write(string.format("\nmost sprites %d, most tiles sent %d, sprites lost %d, error %d, passes %d\n", most[1], most[2], lost, V("last_error"), W("passes_done")))
  f:close()
end
-- SH2_AY: what the tune player gives to the first AY goes to ay.txt, once a frame
if os.getenv("SH2_AY") then
  local file = io.open("ay.txt", "w")
  sh2_ay_frame = emu.add_machine_frame_notifier(function()
    if W("pictures_drawn") == 0 then return end
    local o, noise, m = {}, V("noise") >> 3, V("mixer")
    for n = 0, 2 do
      local p = (W("voices", 14 * n) + W("voices", 14 * n + 8)) & 0xFFFF
      o[2 * n + 1], o[2 * n + 2] = p & 255, p >> 8
      o[9 + n] = math.min(V("voices", 14 * n + 4), 0x7F) >> 3
    end
    o[7], o[8] = (m & 0x38) == 0x38 and 0 or noise, m
    for i, v in ipairs(o) do o[i] = string.format("%02x", v) end
    file:write("ay " .. table.concat(o, " ") .. "\n") file:flush()
  end)
end
-- SH2_STATE: the keys of each pass and the state after it go to state.txt, in the form of
-- test/reference/rules.c
local states, pass_seen = os.getenv("SH2_STATE") and io.open("state.txt", "w"), 0
local function state_write()
  local p = W("passes_done")
  if p == pass_seen or p == 0 or W("pictures_drawn") < 20 then return end
  pass_seen = p
  local w, o = function(n) return V("world", n) end, {}
  local score = ""
  for i = 0, 7 do score = score .. w(world_score + i) end
  o[1] = string.format("%d keys %d stage %d state %d.%d col %d row %d horizon %d lives %d score %s script %04X wait %d hits %d shots %d", p, V("keys_down"),
    w(world_stage), w(world_state), w(world_phase), w(world_column), w(world_row), w(world_horizon), w(world_lives), score, W("world", world_script), w(world_wait), w(world_shot_down), w(world_shots))
  for i = 0, 31 do
    local t = i * thing_bytes
    if V("things", t) ~= 0 then
      o[#o + 1] = string.format("%d x%d y%d z%d l%04X e%d n%d s%d,%d", i, W("things", t + thing_x), V("things", t + thing_y), V("things", t + thing_z),
        W("things", t + thing_sizes), V("things", t + thing_burst), V("things", t + thing_hits), V("things", t + thing_left), V("things", t + thing_bottom))
    end
  end
  states:write(table.concat(o, " | ") .. "\n")
  states:flush()
end
local out, last = io.open("play.txt", "w"), -1
local video = machine.screens[":screen"] or select(2, next(machine.screens))
sh2_frame = emu.add_machine_frame_notifier(function()
  local t = machine.time:as_double()
  if not title and t > 9 and V("back") >= 9 and V("back") <= 16 and W("tiles_made") > 2000 and W("pictures_drawn") > 3 and W("pictures_drawn") < 200 then
    title = t
    local f = io.open("title.txt", "w") f:write(t) f:close()
  end
  if hz and t > 6 and t < 7 then nextregs:write_u8(0x05, nextregs:read_u8(0x05) | 4) end
  if title and watch then
    for n, was in pairs(watch) do
      local v = n:find("world_") and V("world", _G[n]) or V(n)
      if v ~= was then watch[n] = v watched:write(string.format("%.2f %s %d\n", t - title, n, v)) watched:flush() end
    end
  end
  while plan[at] and title and t - title >= plan[at][1] do
    for _, f in ipairs(held) do f:clear_value() end
    held = {}
    for k in plan[at][2]:gmatch("[%w]+") do
      if keys[k] then local f = field(keys[k]) f:set_value(1) held[#held + 1] = f end
    end
    at = at + 1
  end
  while snaps[1] and t >= snaps[1] do
    video:snapshot(string.format("sh2-%06.2f.png", table.remove(snaps, 1)))
  end
  if t < 7 then return end
  if pokes then pokes(t) end
  if states then state_write() end
  if auto then drive(t) end
  if math.floor(t * 2) ~= last then
    last = math.floor(t * 2)
    out:write(string.format("%.1f pc %04X sp %04X ticks %d pictures %d passes %d late %d tiles %d error %d stage %d state %d.%d col %d row %d lives %d over %d enemies %d shots %d script %04X score %s\n",
      t, cpu.state["PC"].value, cpu.state["SP"].value, V("ticks"), W("pictures_drawn"), W("passes_done"), V("late"), W("tiles_made"), V("last_error"),
      V("world", world_stage), V("world", world_state), V("world", world_phase), V("world", world_column), V("world", world_row),
      V("world", world_lives), V("world", world_over), V("world", world_enemies), V("world", world_shots), W("world", world_script),
      (function() local d = "" for i = 0, 7 do d = d .. V("world", world_score + i) end return d end)()))
    out:flush()
  end
end)
