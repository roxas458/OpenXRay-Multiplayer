-- Optional interpreter-level helper regression (no game or native build).
-- Usage: lua tests/party_conditions.lua modding/oxrmp_party_conditions.script
local path = assert(arg[1])
level = nil
dofile(path)
assert(zone_status(10) == nil)
assert(not all_players_inside(10))
local calls = 0
local observed = 1
level = {
    oxrmp_party_restrictor_status = function(id)
        calls = calls + 1
        assert(id == 10)
        return observed
    end
}
assert(not all_players_inside(-1))
assert(not all_players_inside(1.5))
assert(not all_players_inside(65535))
assert(not all_players_inside(-4294967286)) -- must not wrap to ID 10
assert(not all_players_inside(4294967306))
assert(not all_players_inside(math.huge))
assert(not all_players_inside(0/0))
assert(calls == 0)
assert(all_players_inside(10) and calls == 1)
observed = 0
assert(zone_status(10) == false)
assert(not all_players_inside(10))
observed = -1
assert(zone_status(10) == nil)
assert(not all_players_inside(10))
observed = 2
assert(zone_status(10) == nil)
assert(not all_players_inside(10))
print("PARTY_CONDITIONS_LUA_OK")
