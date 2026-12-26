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
)LUA";
inline constexpr std::string_view capture=R"LUA(        oxrmp_observe_surge_roster(self, hides)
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
inline constexpr std::array<Insertion,4> inserts{{
    {9771,UINT64_C(0x2336ac0590f7882d),observer},
    {9924,UINT64_C(0x4ed606ccc17a5d8),capture},
    {50586,UINT64_C(0x949d3c173562f7e9),host_inside},
    {50606,UINT64_C(0xf4d1a4e42680f146),host_outside}
}};
inline std::optional<std::string> adapt(std::string_view source,const Digest& digest){
    if(source.size()!=source_bytes||digest!=source_sha1||fingerprint(source)!=source_fingerprint||
       fingerprint(source.substr(source.size()-16))!=UINT64_C(0x3295cfc0c07b9f26))return {};
    for(const auto& item:inserts)if(item.offset<16||item.offset+16>source.size()||
        fingerprint(source.substr(item.offset-16,32))!=item.context)return {};
    std::size_t size=source.size()+wrappers.size();for(const auto& item:inserts)size+=item.text.size();
    std::string out;out.reserve(size);std::size_t last=0;
    for(const auto& item:inserts){
        if(item.offset<last)return {};
        out.append(source.data()+last,item.offset-last);out.append(item.text.data(),item.text.size());last=item.offset;
    }
    out.append(source.data()+last,source.size()-last);out.append(wrappers.data(),wrappers.size());
    return out.size()==size?std::optional<std::string>(std::move(out)):std::nullopt;
}
}
