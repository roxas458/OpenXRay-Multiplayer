#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace oxrmp::original_surge_task {
// Compatibility pin of one privately supplied AtmosFear variant. No retail
// script body is distributed. Only the exact installed VFS bytes can be
// wrapped in memory; different/stock versions are left completely untouched.
constexpr std::size_t source_bytes=52108;
using Digest=std::array<std::uint8_t,20>;
inline constexpr Digest source_sha1{{0x24,0x06,0x86,0xa7,0xa7,0x05,0x6b,0x52,0x84,0xf0,0x3b,0xa8,0x90,0x11,0xad,0xdb,0xe3,0x8f,0x6b,0xf7}};
inline std::uint64_t fingerprint(std::string_view bytes)noexcept{
    std::uint64_t hash=UINT64_C(0xcbf29ce484222325);
    for(char raw:bytes){hash^=static_cast<unsigned char>(raw);hash*=UINT64_C(1099511628211);}return hash;
}
constexpr std::uint64_t source_fingerprint=UINT64_C(0xfe1c51a020eb38c5);
// Independently authored narrow task-only observation. Conditional shelter
// eligibility can depend on actor-local predicates; do not evaluate them a
// second time or borrow host's answer for the guest. The raw original cover
// roster is inspected solely to distinguish definitely outside EVERY cover
// from inside a conditional (unsupported) cover.
inline constexpr std::string_view observer=R"LUA(
local oxrmp_surge_watch = nil
local function oxrmp_observe_surge_roster(manager, candidates)
    local w = oxrmp_surge_watch
    if not w or w.manager ~= manager or w.seen then return end
    w.seen = true
    local ok, roster = pcall(function()
        local by_id, ids, count = {}, {}, 0
        for _, candidate in pairs(candidates) do
            count = count + 1
            if count > 256 then return nil end
            local id = candidate:id()
            if type(id) ~= 'number' or id < 1 or id >= 65535 or id ~= math.floor(id) then return nil end
            local known = candidate.condlist == nil and 1 or 0
            if by_id[id] ~= nil and by_id[id] ~= known then return nil end
            if by_id[id] == nil then
                if #ids >= 64 then return nil end
                ids[#ids+1] = id
                by_id[id] = known
            end
        end
        if count ~= manager.count or #ids == 0 then return nil end
        table.sort(ids)
        local fields = {}
        for i,id in ipairs(ids) do fields[i] = string.format('%d:%d',id,by_id[id]) end
        return table.concat(fields,',')
    end)
    if ok then w.roster = roster end
end

-- Capture the whole pre-filter original cover roster during the existing
-- original update lookup. No second actor-local condlist evaluation.
local function oxrmp_observe_update_cover(manager, original)
    if oxrmp_surge_watch or not level or type(level.oxrmp_surge_party_active) ~= 'function' or
       type(level.oxrmp_original_surge_telepatic) ~= 'function' or level.oxrmp_surge_party_active() ~= 1 then
        return original(), nil
    end
    local w = {manager=manager}
    oxrmp_surge_watch = w
    local ok, value = pcall(original)
    oxrmp_surge_watch = nil
    if not ok then error(value,0) end
    return value, w.roster
end
local oxrmp_surge_serial = 0
local function oxrmp_observe_repeat_pulse(manager, roster, factor, pulse_type)
    -- Only the actual original post-hit branch invokes us. The second exact
    -- installed AtmosFear module is required; never use the host's calculated
    -- personal outfit/drug power. Native code independently proves guest zero
    -- protection and the current original full shelter roster.
    if not roster or type(factor) ~= 'number' or not atmosfear or
       type(atmosfear.oxrmp_unprotected_surge_power) ~= 'function' then return end
    pcall(function()
        local power = atmosfear.oxrmp_unprotected_surge_power(manager.atmosfear, factor/50, pulse_type)
        if not power or power <= 0 or oxrmp_surge_serial >= 4294967295 then return end
        oxrmp_surge_serial = oxrmp_surge_serial + 1
        level.oxrmp_original_surge_telepatic(roster, oxrmp_surge_serial, power)
    end)
end

-- First wave is distinct from the host's own 1stwavehit stage. Remember
-- only a genuine original pre-threshold phase from the SAME stage table.
-- A mid-surge load/recreated stage or skipped uncertain phase cannot arm.
local oxrmp_wave_phase = nil
local oxrmp_wave_state = nil
local oxrmp_wave_birth_serial = 0
local oxrmp_wave_receipt_serial = 0
local function oxrmp_observe_wave_phase(manager, phase)
    if not manager.started or type(manager.stages) ~= 'table' or type(phase) ~= 'number' then
        oxrmp_wave_phase = nil
        return nil
    end
    local old = oxrmp_wave_phase
    oxrmp_wave_phase = {manager=manager, stages=manager.stages, phase=phase}
    if old and old.manager == manager and old.stages == manager.stages then return old.phase end
end
local function oxrmp_note_wave_birth(manager, prior, phase, tick)
    if not level or type(level.oxrmp_original_first_wave_birth) ~= 'function' or not atmosfear or type(atmosfear.oxrmp_unprotected_surge_wave) ~= 'function' or
       type(prior) ~= 'number' or prior >= 120 or phase < 120 or phase > 122 or phase - prior > 2 or
       oxrmp_wave_birth_serial >= 4294967295 or not manager.started then return end
    pcall(function()
        local wave = manager.blowout_waves[1]
        if not wave or not wave.effect or wave.inited_time ~= tick or not wave.inited_pos or atmosfear.oxrmp_unprotected_surge_wave(manager.atmosfear) ~= 2.5 then return end
        oxrmp_wave_birth_serial = oxrmp_wave_birth_serial + 1
        local accepted = level.oxrmp_original_first_wave_birth(oxrmp_wave_birth_serial, tick, wave.inited_pos.z, prior, phase)
        if accepted then oxrmp_wave_state = {manager=manager, stages=manager.stages, wave=wave, serial=oxrmp_wave_birth_serial} end
    end)
end
local function oxrmp_observe_first_wave(manager, wave, roster, tick, position_z)
    local w = oxrmp_wave_state
    if not w or w.manager ~= manager or w.stages ~= manager.stages or w.wave ~= wave or
       manager.blowout_waves[1] ~= wave or not manager.started or not atmosfear or
       type(atmosfear.oxrmp_unprotected_surge_wave) ~= 'function' then return end
    pcall(function()
        local power = atmosfear.oxrmp_unprotected_surge_wave(manager.atmosfear)
        if not power or oxrmp_wave_receipt_serial >= 4294967295 then return end
        oxrmp_wave_receipt_serial = oxrmp_wave_receipt_serial + 1
        level.oxrmp_original_first_wave_observation(roster or '', w.serial, oxrmp_wave_receipt_serial, tick, position_z, power)
    end)
end
oxrmp_note_wave_end = function(manager)
    local w = oxrmp_wave_state
    if not w or w.manager ~= manager or manager.started or not manager.finished or
       not level or type(level.oxrmp_original_first_wave_end) ~= 'function' then return end
    pcall(function()
        local closed = level.oxrmp_original_first_wave_end(w.serial)
        if closed then oxrmp_wave_state = nil end
    end)
end
-- Observe the independent original second-wave stage; do not read host
-- 2ndwavehit, persistent mark counter, anabiotic flags or survival result.
local oxrmp_final_state = nil
local oxrmp_final_serial = 0
local function oxrmp_note_final_birth(manager, prior, phase, tick)
    if not level or type(level.oxrmp_original_final_wave_birth) ~= 'function' or not atmosfear or
       type(atmosfear.oxrmp_final_wave_enabled) ~= 'function' or type(prior) ~= 'number' or
       prior >= 168 or phase < 168 or phase > 170 or phase - prior > 2 or
       oxrmp_final_serial >= 4294967295 or not manager.started then return end
    pcall(function()
        local wave = manager.blowout_waves[2]
        if not wave or not wave.effect or wave.inited_time ~= tick or not wave.inited_pos or
           not atmosfear.oxrmp_final_wave_enabled(manager.atmosfear) then return end
        oxrmp_final_serial = oxrmp_final_serial + 1
        local accepted = level.oxrmp_original_final_wave_birth(oxrmp_final_serial, tick, wave.inited_pos.z, prior, phase)
        if accepted then oxrmp_final_state = {manager=manager, stages=manager.stages, wave=wave, serial=oxrmp_final_serial} end
    end)
end
local function oxrmp_observe_final_wave(manager, wave, roster, tick, position_z)
    local w = oxrmp_final_state
    if not w or w.manager ~= manager or w.stages ~= manager.stages or w.wave ~= wave or
       manager.blowout_waves[2] ~= wave or not manager.started or not atmosfear or
       type(atmosfear.oxrmp_final_wave_enabled) ~= 'function' then return end
    pcall(function()
        if not atmosfear.oxrmp_final_wave_enabled(manager.atmosfear) then return end
        level.oxrmp_original_final_wave_observation(roster or '', w.serial, tick, position_z)
    end)
end
oxrmp_note_final_wave_end = function(manager)
    local w = oxrmp_final_state
    if not w or w.manager ~= manager or manager.started or not manager.finished or
       not level or type(level.oxrmp_original_final_wave_end) ~= 'function' then return end
    pcall(function()
        if level.oxrmp_original_final_wave_end(w.serial) then oxrmp_final_state = nil end
    end)
end

)LUA";
inline constexpr std::string_view wave_forward=R"LUA(local oxrmp_note_wave_end, oxrmp_note_final_wave_end
)LUA";
inline constexpr std::string_view wave_ended=R"LUA(
    if oxrmp_note_wave_end then oxrmp_note_wave_end(self) end
    if oxrmp_note_final_wave_end then oxrmp_note_final_wave_end(self) end
)LUA";
inline constexpr std::string_view wave_phase=R"LUA(local oxrmp_prior_wave_phase = oxrmp_observe_wave_phase(self, diff_sec)
            )LUA";
inline constexpr std::string_view wave_born=R"LUA(
                oxrmp_note_wave_birth(self, oxrmp_prior_wave_phase, diff_sec, diff_game_sec)
)LUA";
inline constexpr std::string_view final_born=R"LUA(
                oxrmp_note_final_birth(self, oxrmp_prior_wave_phase, diff_sec, diff_game_sec)
)LUA";
inline constexpr std::string_view wave_observed=R"LUA(
                    if k == 1 then oxrmp_observe_first_wave(self, wave, oxrmp_pulse_roster, diff_game_sec, wave_pos.z) end
                    if k == 2 then oxrmp_observe_final_wave(self, wave, oxrmp_pulse_roster, diff_game_sec, wave_pos.z) end
)LUA";
inline constexpr std::string_view capture=R"LUA(        oxrmp_observe_surge_roster(self, hides)
)LUA";
inline constexpr std::string_view update_capture_name=", oxrmp_pulse_roster";
inline constexpr std::string_view update_capture_begin="oxrmp_observe_update_cover(self, function() return ";
inline constexpr std::string_view update_capture_end=" end)";
// Exact generated (not original private) Lua call-site line numbers. The
// pinned namespace preamble is one physical Lua source line with no newline.
constexpr int repeat_native_line=354,repeat_update_line=846;
constexpr int wave_birth_native_line=382,wave_birth_update_line=676,wave_plane_native_line=395,wave_plane_update_line=860,wave_end_native_line=403,wave_end_update_line=277;
constexpr int final_birth_native_line=421,final_birth_update_line=700,final_plane_native_line=432,final_plane_update_line=861,final_end_native_line=440,final_end_update_line=278;
inline constexpr std::string_view repeat_observed=R"LUA(
                    oxrmp_observe_repeat_pulse(self, oxrmp_pulse_roster, self.hitFactor, h.type)
)LUA";
inline constexpr std::string_view host_inside=R"LUA(        if oxrmp_surge_watch then oxrmp_surge_watch.host_covered=true; oxrmp_surge_watch.nearest=cover_id end
)LUA";
inline constexpr std::string_view host_outside=R"LUA(        if oxrmp_surge_watch then oxrmp_surge_watch.host_covered=false; oxrmp_surge_watch.nearest=cover_id end
)LUA";
inline constexpr std::string_view wrappers=R"LUA(
-- OXRMP: the original gameplay shelter/destruction/condition code remains authoritative.
-- Only these stock task queries can continue pointing to a shelter while an
-- exact admitted companion is provably outside all actual original shelters.
do
    local original_descr = get_task_descr
    local original_target = get_task_target
    local function task_observation(original)
        if oxrmp_surge_watch or not level or type(level.oxrmp_surge_party_active) ~= 'function' or
           type(level.oxrmp_surge_roster_status) ~= 'function' or level.oxrmp_surge_party_active() ~= 1 then
            return original(), nil
        end
        local manager = get_surge_manager()
        if not manager or not manager.started then return original(), nil end
        local w = {manager=manager}
        oxrmp_surge_watch = w
        local ok, value = pcall(original)
        oxrmp_surge_watch = nil
        if not ok then error(value,0) end
        if w.host_covered ~= true or type(w.nearest) ~= 'number' or type(w.roster) ~= 'string' then return value,nil end
        -- 0 is a genuine guest outside the entire original raw cover roster.
        -- 1 is an unconditional hidden guest; 2 is a conditional/unknown
        -- cover. Unavailability and uncertainty leave the stock task alone.
        if level.oxrmp_surge_roster_status(w.roster,w.nearest) == 0 then return value,w.nearest end
        return value,nil
    end
    get_task_descr = function()
        local value, exposed = task_observation(original_descr)
        if exposed then return game.translate_string('hide_from_surge_descr_1_a') end
        return value
    end
    get_task_target = function()
        local value, exposed = task_observation(original_target)
        if value == nil and exposed then return exposed end
        return value
    end
end
)LUA";
struct Insertion{std::size_t offset;std::uint64_t context;std::string_view text;bool pulse{};};
// Offset windows are independent hashes of the private source's exact
// insertion boundaries. No original function body/line is embedded here.
inline constexpr std::array<Insertion,14> inserts{{
    {1070,UINT64_C(0xfbedbad7ba3e990d),wave_forward},
    {9265,UINT64_C(0xd96601e529a51ef8),wave_ended,true},
    {9771,UINT64_C(0x2336ac0590f7882d),observer},
    {9924,UINT64_C(0x4ed606ccc17a5d8),capture},
    {20209,UINT64_C(0x7166fcea2e32884c),wave_phase,true},
    {20335,UINT64_C(0x64520342e15b5511),wave_born,true},
    {21440,UINT64_C(0x99116ad31bd1cd44),final_born,true},
    {25970,UINT64_C(0x728f0eb5b926b37e),update_capture_name,true},
    {25973,UINT64_C(0x03689849680746d3),update_capture_begin,true},
    {25997,UINT64_C(0x1b61da862239e530),update_capture_end,true},
    {28889,UINT64_C(0xb9d6bbe42169f4fc),repeat_observed,true},
    {29351,UINT64_C(0xb7f80eba242a43a6),wave_observed,true},
    {50586,UINT64_C(0x949d3c173562f7e9),host_inside},
    {50606,UINT64_C(0xf4d1a4e42680f146),host_outside}
}};
inline std::optional<std::string> adapt(std::string_view source,const Digest& digest,bool pulses=false){
    if(source.size()!=source_bytes||digest!=source_sha1||fingerprint(source)!=source_fingerprint||
       fingerprint(source.substr(source.size()-16))!=UINT64_C(0x3295cfc0c07b9f26))return {};
    for(const auto& item:inserts)if(item.offset<16||item.offset+16>source.size()||
        fingerprint(source.substr(item.offset-16,32))!=item.context)return {};
    const auto use=[&](const Insertion& item){return pulses||!item.pulse;};
    std::size_t size=source.size()+wrappers.size();for(const auto& item:inserts)if(use(item))size+=item.text.size();
    std::string out;out.reserve(size);std::size_t last=0;
    for(const auto& item:inserts){
        if(!use(item))continue;
        if(item.offset<last)return {};
        out.append(source.data()+last,item.offset-last);out.append(item.text.data(),item.text.size());last=item.offset;
    }
    out.append(source.data()+last,source.size()-last);out.append(wrappers.data(),wrappers.size());
    return out.size()==size?std::optional<std::string>(std::move(out)):std::nullopt;
}
// Separate exact privately supplied AtmosFear3 module. Its original hit_power
// applies outfit, helmet and drug protection to the passed base. Our helper
// authorizes the independent zero-protection case only: native guest admission
// separately excludes worn outfit, helmet, belt and boosts. Never substitute
// db.actor or invoke the original host-personal protection method twice.
constexpr std::size_t config_bytes=3495;
inline constexpr Digest config_sha1{{0x61,0x8e,0xf9,0xfb,0x75,0x3b,0xa7,0xa9,0x62,0xdc,0x5d,0xb3,0x63,0xde,0xb7,0xc9,0x99,0xf7,0xa1,0xa1}};
constexpr std::uint64_t config_fingerprint=UINT64_C(0xb35bbc3355977f10);
inline bool exact_config(std::string_view source,const Digest& digest)noexcept{
    return source.size()==config_bytes&&digest==config_sha1&&fingerprint(source)==config_fingerprint;
}
constexpr std::size_t atmosfear_bytes=13927;
inline constexpr Digest atmosfear_sha1{{0x86,0x96,0x82,0xcb,0xf3,0xee,0x54,0xbf,0x08,0x67,0x2e,0xc8,0xc8,0x51,0x10,0x27,0xff,0xb0,0xe7,0x9c}};
constexpr std::uint64_t atmosfear_fingerprint=UINT64_C(0x9afb2f6d579a1d97);
inline constexpr std::string_view atmosfear_observer=R"LUA(
do
    local original_power = CAtmosFear.hit_power
    function oxrmp_unprotected_surge_power(manager, base, pulse_type)
        if not manager or manager ~= atmosfear or type(original_power) ~= 'function' or manager.hit_power ~= original_power or
           type(base) ~= 'number' or base ~= base or base <= 0 or base > 1 or pulse_type ~= hit.telepatic or
           manager.god_mode then return nil end
        return base
    end
    -- Separate original first-wave zero-protection strength (not a general
    -- power argument). Native independently proves no equipped protection.
    function oxrmp_unprotected_surge_wave(manager)
        if not manager or manager ~= atmosfear or type(original_power) ~= 'function' or manager.hit_power ~= original_power or
           manager.god_mode then return nil end
        return 2.5
    end
    -- Exact original manager/method proof, not outfit proof or a personal
    -- survival query. Only normal non-God-mode original final branches.
    function oxrmp_final_wave_enabled(manager)
        return manager and manager == atmosfear and type(original_power) == 'function' and
            manager.hit_power == original_power and not manager.god_mode and type(manager.opt_blowout_fate) == 'string'
    end
end
)LUA";
inline std::optional<std::string> adapt_atmosfear(std::string_view source,const Digest& digest){
    if(source.size()!=atmosfear_bytes||digest!=atmosfear_sha1||fingerprint(source)!=atmosfear_fingerprint||
       fingerprint(source.substr(source.size()-16))!=UINT64_C(0xb43b67a8d1bc72da))return {};
    std::string out(source);out.append(atmosfear_observer.data(),atmosfear_observer.size());return out;
}

}
