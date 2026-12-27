#pragma once
#include "original_surge_task_adapter.hpp"
// The vanilla Call of Pripyat timed event is NOT the AtmosFear moving
// plane. Preserve all original bytes, host callbacks and return values.
// Pins and insertion window fingerprints only; hosts supply their own files.
namespace oxrmp::original_surge_task::cop {
struct Pin {std::size_t size;Digest sha;std::uint64_t stamp;};
inline constexpr Pin manager{23223,{{0x62,0x79,0x55,0x3a,0xea,0x03,0x18,0xf7,0x65,0x93,0x86,0x34,0x93,0xbd,0x9c,0x2c,0x6b,0x38,0xde,0x21}},UINT64_C(0x74878749ec36689a)};
inline constexpr Pin config{3514,{{0x5b,0x1a,0xd9,0x4c,0x62,0x28,0xba,0x28,0x91,0xf9,0xec,0x1f,0x84,0xc2,0xa5,0xf7,0x7c,0x70,0x77,0xb4}},UINT64_C(0x5de9c89c4eda0d6b)};
inline constexpr Pin binder{19492,{{0x79,0x17,0x76,0xde,0x47,0x4f,0x3f,0x94,0x54,0x0f,0xf2,0xe5,0x80,0x50,0x18,0x7c,0x2e,0xc8,0x76,0xe7}},UINT64_C(0xb0750cee449de13d)};
inline constexpr Pin statistic{18837,{{0x95,0x21,0x1e,0xa2,0xee,0x10,0xab,0xd2,0xa0,0x14,0x50,0x27,0xce,0x71,0x56,0xd2,0x20,0x6a,0x99,0x44}},UINT64_C(0xca9b7e72e7c5059c)};

inline bool matches(const Pin& pin,std::string_view bytes,const Digest& digest)noexcept{
    return bytes.size()==pin.size&&digest==pin.sha&&fingerprint(bytes)==pin.stamp;
}
inline constexpr std::string_view cop_observer=R"LUA(
local oxrmp_surge_watch, oxrmp_episode
local oxrmp_sequence = 0
local function oxrmp_cop_roster(manager, candidates)
    local w=oxrmp_surge_watch
    if not w or w.manager~=manager or w.seen then return end
    w.seen=true
    local ok, result=pcall(function()
        local ids, by, count={}, {}, 0
        for _, zone in pairs(candidates) do
            count=count+1
            if count>256 then return nil end
            local id=zone:id()
            if type(id)~='number' or id<1 or id>=65535 or math.floor(id)~=id then return nil end
            local bit=zone.condlist==nil and 1 or 0
            if by[id]~=nil and by[id]~=bit then return nil end
            if by[id]==nil then
                if #ids>=64 then return nil end
                by[id]=bit
                ids[#ids+1]=id
            end
        end
        if count~=manager.count or #ids==0 then return nil end
        table.sort(ids)
        local fields={}
        for i,id in ipairs(ids) do fields[i]=string.format('%d:%d',id,by[id]) end
        return table.concat(fields,',')
    end)
    if ok then w.roster=result end
end
local function oxrmp_cop_lookup(manager, original)
    if oxrmp_surge_watch or not oxrmp_episode or oxrmp_episode.manager~=manager or not level or
       type(level.oxrmp_cop_surge_event)~='function' or level.oxrmp_surge_party_active()~=1 then return original(), nil end
    local w={manager=manager}
    oxrmp_surge_watch=w
    local ok, result=pcall(original)
    oxrmp_surge_watch=nil
    if not ok then error(result,0) end
    return result,w.roster
end
local function oxrmp_cop_event(manager, roster, phase, final)
    local e=oxrmp_episode
    if not e or e.manager~=manager or manager~=surge_manager or not manager.started or
       manager.finished or e.spent or (not final and not roster) or not level or type(level.oxrmp_cop_surge_event)~='function' or oxrmp_sequence>=4294967295 then return end
    if final then e.spent=true
    elseif manager.ui_disabled or type(phase)~='number' or phase<141 or phase>=190 then return end
    oxrmp_sequence=oxrmp_sequence+1
    pcall(function()
        level.oxrmp_cop_surge_event(roster or '',oxrmp_sequence,phase,final)
    end)
end
)LUA";
inline constexpr std::string_view capture=R"LUA(        oxrmp_cop_roster(self,hides)
)LUA";
inline constexpr std::string_view lookup_names=R"LUA(, oxrmp_cop_raw)LUA";
inline constexpr std::string_view lookup_before=R"LUA(oxrmp_cop_lookup(self, function() return )LUA";
inline constexpr std::string_view lookup_after=R"LUA( end))LUA";
inline constexpr std::string_view event=R"LUA(            oxrmp_cop_event(self,oxrmp_cop_raw,diff_sec,false)
)LUA";
inline constexpr std::string_view reset=R"LUA(        oxrmp_episode={manager=self,spent=false}
)LUA";
inline constexpr std::string_view final=R"LUA(    oxrmp_cop_event(self,oxrmp_cop_raw,0,true)
)LUA";
inline constexpr std::string_view restored=R"LUA(    -- Stock load has read both start and final-applied fields. Never replay a final already settled in the save.
    oxrmp_episode=nil
    if self.started and not self.finished and not self.ui_disabled and self.inited_time then oxrmp_episode={manager=self,spent=false} end
)LUA";
inline constexpr std::string_view host_in=R"LUA(        if oxrmp_surge_watch then oxrmp_surge_watch.host_covered=true; oxrmp_surge_watch.nearest=cover_id end
)LUA";
inline constexpr std::string_view host_out=R"LUA(        if oxrmp_surge_watch then oxrmp_surge_watch.host_covered=false; oxrmp_surge_watch.nearest=cover_id end
)LUA";
constexpr int native_line=146,update_line=275,final_line=591;
// Exact appended stock task wrappers, validated against the installed
// vanilla manager. They are read-only and never enter a surge damage lane.
constexpr int task_native_line=847,task_descr_line=851,task_target_line=856;
inline constexpr std::array<Insertion,14> additions{{
    {2995,UINT64_C(0xab49e134ce061f30),cop_observer},
    {3154,UINT64_C(0x3138d3178999248),capture},
    {5514,UINT64_C(0x9f484ed6fcdb8927),lookup_names},
    {5517,UINT64_C(0x3689849680746d3),lookup_before},
    {5541,UINT64_C(0xb1a838a5e9357139),lookup_after},
    {7067,UINT64_C(0xbd1a2878b45bfb3d),event},
    {10494,UINT64_C(0xe430b387bacda26a),reset},
    {17126,UINT64_C(0x818a8f4d7f7d2cf8),lookup_names},
    {17129,UINT64_C(0x591106e189c7aaac),lookup_before},
    {17153,UINT64_C(0xbb411778225e13d2),lookup_after},
    {17155,UINT64_C(0xdcb4de3434732289),final},
    {21371,UINT64_C(0x37daf4c009aead84),restored},
    {21974,UINT64_C(0xc92307ffa439c7a3),host_in},
    {21996,UINT64_C(0xb57ae9e5362a7305),host_out},
}};
inline std::optional<std::string> adapt(std::string_view source,const Digest& digest){
    if(!matches(manager,source,digest))return {};
    std::string out;out.reserve(source.size()+cop_observer.size()+wrappers.size()+1024);std::size_t last=0;
    for(const auto& i:additions){
        if(i.offset<last||i.offset<16||i.offset+16>source.size()||
           fingerprint(source.substr(i.offset-16,32))!=i.context)return {};
        out.append(source.data()+last,i.offset-last);out.append(i.text.data(),i.text.size());last=i.offset;
    }
    out.append(source.data()+last,source.size()-last);out.append(wrappers.data(),wrappers.size());return out;
}
}
