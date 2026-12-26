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
)LUA";
inline constexpr std::string_view capture=R"LUA(        oxrmp_observe_surge_roster(self, hides)
)LUA";
inline constexpr std::string_view update_capture_name=", oxrmp_pulse_roster";
inline constexpr std::string_view update_capture_begin="oxrmp_observe_update_cover(self, function() return ";
inline constexpr std::string_view update_capture_end=" end)";
// Exact generated (not original private) Lua call-site line numbers. The
// pinned namespace preamble is one physical Lua source line with no newline.
constexpr int repeat_native_line=350,repeat_update_line=750;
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
struct Insertion{std::size_t offset;std::uint64_t context;std::string_view text;};
// Offset windows are independent hashes of the private source's exact
// insertion boundaries. No original function body/line is embedded here.
inline constexpr std::array<Insertion,8> inserts{{
    {9771,UINT64_C(0x2336ac0590f7882d),observer},
    {9924,UINT64_C(0x4ed606ccc17a5d8),capture},
    {25970,UINT64_C(0x728f0eb5b926b37e),update_capture_name},
    {25973,UINT64_C(0x03689849680746d3),update_capture_begin},
    {25997,UINT64_C(0x1b61da862239e530),update_capture_end},
    {28889,UINT64_C(0xb9d6bbe42169f4fc),repeat_observed},
    {50586,UINT64_C(0x949d3c173562f7e9),host_inside},
    {50606,UINT64_C(0xf4d1a4e42680f146),host_outside}
}};
inline std::optional<std::string> adapt(std::string_view source,const Digest& digest,bool pulses=false){
    if(source.size()!=source_bytes||digest!=source_sha1||fingerprint(source)!=source_fingerprint||
       fingerprint(source.substr(source.size()-16))!=UINT64_C(0x3295cfc0c07b9f26))return {};
    for(const auto& item:inserts)if(item.offset<16||item.offset+16>source.size()||
        fingerprint(source.substr(item.offset-16,32))!=item.context)return {};
    const auto use=[&](const Insertion& item){return pulses||item.offset<25970||item.offset>28889;};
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
end
)LUA";
inline std::optional<std::string> adapt_atmosfear(std::string_view source,const Digest& digest){
    if(source.size()!=atmosfear_bytes||digest!=atmosfear_sha1||fingerprint(source)!=atmosfear_fingerprint||
       fingerprint(source.substr(source.size()-16))!=UINT64_C(0xb43b67a8d1bc72da))return {};
    std::string out(source);out.append(atmosfear_observer.data(),atmosfear_observer.size());return out;
}

}
