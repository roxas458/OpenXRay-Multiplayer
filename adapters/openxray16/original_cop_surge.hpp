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

// Extra opt-in compatibility metadata for the exact shared-world cover
// predicates. Failure never disables the earlier unconditional CoP lane.
struct NamedPin {const char* name;Pin pin;};
inline constexpr std::array<NamedPin,7> cover_inputs{{
    {"xr_logic.script",{53145,{{0xf5,0x27,0x79,0x6a,0x76,0x2a,0x0b,0x8a,0xd8,0x57,0x60,0x9e,0x2a,0x14,0x3c,0x5a,0xa1,0x39,0x88,0x1b}},UINT64_C(0xfa3f65b57448548e)}},
    {"xr_conditions.script",{48295,{{0xeb,0x7d,0xf1,0xc9,0x8d,0xa9,0xb7,0xe3,0xf8,0x76,0x6f,0x66,0xf9,0x9a,0xfd,0x17,0xe4,0xe1,0xa7,0x45}},UINT64_C(0x7a23dcc94914b744)}},
    {"sim_board.script",{19727,{{0x6d,0xba,0x0d,0xb0,0x0b,0xcb,0x26,0x95,0x26,0xbe,0xe2,0x48,0x24,0x2b,0x86,0x53,0xe5,0x28,0x09,0x9d}},UINT64_C(0xbb0ed0d5ca002053)}},
    {"smart_terrain.script",{48098,{{0x2a,0x5a,0x08,0x21,0xbe,0x8b,0xe5,0xa9,0x36,0x0c,0x41,0x5c,0x2d,0x8b,0x7f,0x08,0xb9,0xb5,0x26,0x69}},UINT64_C(0xa8242b700d0c9ee2)}},
    {"smart_terrain_control.script",{3565,{{0xec,0x5e,0x81,0xce,0x76,0x5b,0xdc,0x88,0xb6,0xd7,0x6d,0x2f,0xd1,0xd8,0x14,0x41,0xe6,0x5c,0xd0,0xad}},UINT64_C(0x4dbd7e7726e371b0)}},
    {"_g.script",{23059,{{0x84,0x0c,0x15,0xba,0x7d,0x40,0xdc,0xaf,0xbf,0x67,0x5b,0x59,0xc4,0xa1,0x0f,0xc0,0x36,0x07,0x70,0xdb}},UINT64_C(0x161d673d2305c7bd)}},
    {"story_objects.script",{3609,{{0x76,0xb0,0x60,0xd3,0xba,0x36,0x80,0x1c,0x98,0x97,0x6a,0xfe,0xb0,0x95,0x9d,0x89,0x33,0x01,0x85,0x57}},UINT64_C(0x75ec31ef93313512)}}
}};
inline constexpr Pin cover_utils{22087,{{0x08,0xa1,0x3b,0x41,0x60,0xce,0xd7,0x15,0x0c,0x29,0x39,0x7e,0x33,0xbe,0x42,0xdd,0x3a,0x5c,0x03,0xe2}},UINT64_C(0xf91d80eac3ead2e9)};
// Independent native plateau geometry; never a shared host-actor result.
inline constexpr std::string_view plateau_cover="zat_surge_hide_b28", plateau_zone="zat_sr_plateu";
// Only reviewed shared world latch recipes; a personal access pass,
// relation to bandits, item loss or actor-specific geometric test has no
// general group meaning and remains unknown. The real original host
// condlist still runs once. This metadata only validates its result.
struct WorldInfoBranch{std::string_view flags;bool allowed;};
struct WorldInfoCover{std::string_view name;std::array<WorldInfoBranch,4> branches;unsigned count;};
inline constexpr std::array<WorldInfoCover,8> world_info_covers{{
    {"zat_surge_hide_b103",{{{"+zat_b103_merc_task_done",true},{"",false}}},2},
    {"zat_surge_hide_a23",{{{"+zat_a23_actor_used_access_card",true},{"",false}}},2},
    {"zat_b22_stalker_medic_identified",{{{"+zat_b22_can_go_in",true},{"",false}}},2},
    {"zat_surge_hide_b38_down",{{{"+zat_b38_lift_opened",true},{"",false}}},2},
    {"jup_surge_hide_b207",{{{"-jup_b207_morgan_gived_depot -jup_b207_freedom_knows_about_depot -jup_b207_duty_knows_about_depot",false},{"",true}}},2},
    {"jup_surge_hide_a10",{{{"+jup_a10_fals",true},{"+jup_a10_vano_give_task_end",true},{"-jup_a10_vano_give_task",false},{"",true}}},4},
    {"jup_surge_hide_b205",{{{"+jup_b205_pass_code_valide",true},{"",false}}},2},
    {"pri_surge_hide_b303",{{{"+pri_b303_door_closed",true},{"",false}}},2}
}};
inline const WorldInfoCover* world_info_cover(std::string_view name)noexcept{
    for(const auto& row:world_info_covers)if(row.name==name)return &row;
    return nullptr;
}
template<class Read>std::optional<bool> evaluate_world_info(const WorldInfoCover& recipe,Read&& read){
    if(!recipe.count||recipe.count>recipe.branches.size())return {};
    for(unsigned n=0;n<recipe.count;++n){
        const auto& row=recipe.branches[n];auto rest=row.flags;bool match=true;unsigned checks=0;
        while(!rest.empty()){
            const auto space=rest.find(' ');const auto flag=rest.substr(0,space);
            if(flag.size()<2||++checks>4||(flag[0]!='+'&&flag[0]!='-'))return {};
            const auto value=read(flag.substr(1));if(!value)return {};
            if(*value!=(flag[0]=='+'))match=false;
            if(space==std::string_view::npos)break;
            rest.remove_prefix(space+1);
        }
        if(match)return row.allowed;
    }
    return {};
}
enum class SharedCoverKind {none,literal,alarm,squad,world_info};
inline SharedCoverKind shared_cover_kind(std::string_view name)noexcept{
    if(name=="zat_surge_hide_b100"||name=="zat_b103_surge_hide_2")return SharedCoverKind::literal;
    if(name=="zat_surge_hide_a2"||name=="jup_surge_hide_a6"||name=="jup_surge_hide_b41"||name=="pri_surge_hide_a16")return SharedCoverKind::alarm;
    if(name=="zat_surge_hide_b40")return SharedCoverKind::squad;
    if(world_info_cover(name))return SharedCoverKind::world_info;
    return SharedCoverKind::none;
}
inline bool matches(const Pin& pin,std::string_view bytes,const Digest& digest)noexcept{
    return bytes.size()==pin.size&&digest==pin.sha&&fingerprint(bytes)==pin.stamp;
}
inline constexpr std::string_view cop_observer=R"LUA(
local oxrmp_surge_watch, oxrmp_episode
local oxrmp_sequence = 0
local oxrmp_cover_pinned = 0
-- Other actor-local flags/positions, random or effects-bearing condlists remain
-- unknown. The following finite world recipes are independent of actor.
local oxrmp_alarm_covers = {zat_surge_hide_a2='zat_stalker_base_smart',jup_surge_hide_a6='jup_a6',jup_surge_hide_b41='jup_b41',pri_surge_hide_a16='pri_a16'}
local oxrmp_literal_covers = {zat_surge_hide_b100='true',zat_b103_surge_hide_2='false'}
local function oxrmp_cover_shape(t, keys)
    if type(t)~='table' or getmetatable(t)~=nil then return false end
    local n=0
    for k in next,t do n=n+1; if n>8 or not keys[k] then return false end end
    return true
end
local function oxrmp_empty(t) return type(t)=='table' and getmetatable(t)==nil and next(t)==nil end
local function oxrmp_cover_row(t, section)
    return oxrmp_cover_shape(t,{section=true,infop_check=true,infop_set=true}) and t.section==section and oxrmp_empty(t.infop_set)
end
local oxrmp_world_info_covers = {
    zat_surge_hide_b103={{'+zat_b103_merc_task_done','true'},{'','false'}},
    zat_surge_hide_a23={{'+zat_a23_actor_used_access_card','true'},{'','false'}},
    zat_b22_stalker_medic_identified={{'+zat_b22_can_go_in','true'},{'','false'}},
    zat_surge_hide_b38_down={{'+zat_b38_lift_opened','true'},{'','false'}},
    jup_surge_hide_b207={{'-jup_b207_morgan_gived_depot -jup_b207_freedom_knows_about_depot -jup_b207_duty_knows_about_depot','false'},{'','true'}},
    jup_surge_hide_a10={{'+jup_a10_fals','true'},{'+jup_a10_vano_give_task_end','true'},{'-jup_a10_vano_give_task','false'},{'','true'}},
    jup_surge_hide_b205={{'+jup_b205_pass_code_valide','true'},{'','false'}},
    pri_surge_hide_b303={{'+pri_b303_door_closed','true'},{'','false'}}
}
local function oxrmp_world_info_cover(list, recipe)
    local keys={}
    for i=1,#recipe do keys[i]=true end
    if not oxrmp_cover_shape(list,keys) then return false end
    for i,want in ipairs(recipe) do
        local row=list[i]
        if not oxrmp_cover_row(row,want[2]) or type(row.infop_check)~='table' or getmetatable(row.infop_check)~=nil then return false end
        local required, k={}, 0
        for sign,name in string.gmatch(want[1],'([+-])([%w_]+)') do
            k=k+1;required[k]=true
            local check=row.infop_check and row.infop_check[k]
            if not oxrmp_cover_shape(check,{name=true,required=true}) or check.name~=name or
               check.required~=(sign=='+') then return false end
        end
        if not oxrmp_cover_shape(row.infop_check,required) then return false end
    end
    return true
end
-- This exact stock condition refers to the current actor's point in the
-- plateau restrictor, rather than a global story latch or a shared result.
local function oxrmp_plateau_cover(name, list)
    if name~='zat_surge_hide_b28' or math.floor(oxrmp_cover_pinned/16)%2~=1 then return false end
    if not oxrmp_cover_shape(list,{[1]=true,[2]=true}) or not oxrmp_cover_row(list[1],'true') or
       not oxrmp_cover_row(list[2],'false') or not oxrmp_empty(list[2].infop_check) then return false end
    local checks=list[1].infop_check
    if not oxrmp_cover_shape(checks,{[1]=true}) then return false end
    local check=checks[1]
    return oxrmp_cover_shape(check,{func=true,expected=true,params=true}) and check.func=='actor_in_zone' and
        check.expected==true and oxrmp_cover_shape(check.params,{[1]=true}) and check.params[1]=='zat_sr_plateu'
end
local function oxrmp_shared_cover(candidate, value)
    if oxrmp_cover_pinned==0 or (value~='true' and value~='false') then return nil end
    local name=candidate:name()
    local list=candidate.condlist
    if oxrmp_plateau_cover(name,list) then return value=='true' and 7 or 6 end
    local world_info=oxrmp_world_info_covers[name]
    local literal=oxrmp_literal_covers[name]
    if world_info then
        if math.floor(oxrmp_cover_pinned/8)%2~=1 or not oxrmp_world_info_cover(list,world_info) then return nil end
    elseif literal then
        if oxrmp_cover_pinned%2~=1 then return nil end
        if not oxrmp_cover_shape(list,{[1]=true}) or not oxrmp_cover_row(list[1],literal) or not oxrmp_empty(list[1].infop_check) or value~=literal then return nil end
    else
        local smart=oxrmp_alarm_covers[name]
        local squad=name=='zat_surge_hide_b40'
        if not smart and not squad then return nil end
        local capability=squad and 4 or 2
        if math.floor(oxrmp_cover_pinned/capability)%2~=1 then return nil end
        if not oxrmp_cover_shape(list,{[1]=true,[2]=true}) or not oxrmp_cover_row(list[1],squad and 'false' or 'true') or
           not oxrmp_cover_row(list[2],squad and 'true' or 'false') or not oxrmp_empty(list[2].infop_check) then return nil end
        local conditions=list[1].infop_check
        if not oxrmp_cover_shape(conditions,{[1]=true}) then return nil end
        local check=conditions[1]
        if not oxrmp_cover_shape(check,{func=true,expected=true,params=true}) or check.expected~=true then return nil end
        local params=check.params
        if squad then
            if check.func~='squad_exist' or not oxrmp_cover_shape(params,{[1]=true}) or params[1]~='zat_b40_merc_squad' then return nil end
        else
            if check.func~='check_smart_alarm_status' or not oxrmp_cover_shape(params,{[1]=true,[2]=true}) or params[1]~=smart or params[2]~='normal' then return nil end
        end
    end
    -- These are results from the existing stock world-only callback, not
    -- another condlist execution. 2=denied, 3=eligible, 0=unknown.
    return value=='true' and 3 or 2
end
local function oxrmp_cover_text(w)
    local fields={}
    for i,id in ipairs(w.ids) do fields[i]=string.format('%d:%d',id,w.by[id]) end
    return table.concat(fields,',')
end
local function oxrmp_cop_cover_result(manager,candidate,value)
    local w=oxrmp_surge_watch
    if not w or w.manager~=manager or not w.by or not candidate then return end
    pcall(function()
        local id=candidate:id()
        if not rawequal(w.candidates[id],candidate) or not w.by[id] or w.by[id]==1 then return end
        local ok, bit=pcall(oxrmp_shared_cover,candidate,value)
        bit=ok and bit or 0
        local prior=w.proven[id]
        if prior~=nil and prior~=bit then bit=0 end
        w.proven[id]=bit;w.by[id]=bit;w.roster=oxrmp_cover_text(w)
    end)
end
local function oxrmp_cop_roster(manager, candidates)
    local w=oxrmp_surge_watch
    if not w or w.manager~=manager or w.seen then return end
    w.seen=true
    local ok, result=pcall(function()
        local ids, by, objects, count={}, {}, {}, 0
        for _, zone in pairs(candidates) do
            count=count+1
            if count>256 then return nil end
            local id=zone:id()
            if type(id)~='number' or id<1 or id>=65535 or math.floor(id)~=id then return nil end
            local bit=zone.condlist==nil and 1 or 0
            if bit==0 and math.floor(oxrmp_cover_pinned/8)%2==1 then
                local recipe=oxrmp_world_info_covers[zone:name()]
                if recipe and oxrmp_world_info_cover(zone.condlist,recipe) then bit=4 end
            end
            if bit==0 and oxrmp_plateau_cover(zone:name(),zone.condlist) then bit=5 end
            if by[id]~=nil and (by[id]~=bit or not rawequal(objects[id],zone)) then return nil end
            if by[id]==nil then
                if #ids>=64 then return nil end
                by[id]=bit;objects[id]=zone
                ids[#ids+1]=id
            end
        end
        if count~=manager.count or #ids==0 then return nil end
        table.sort(ids)
        w.ids=ids;w.by=by;w.candidates=objects;w.proven={}
        return oxrmp_cover_text(w)
    end)
    if ok then w.roster=result end
end
-- Only an actually loaded, still unfinished save episode may reach the
-- special stock end_surge final after its original flags/WFX changed.
local function oxrmp_loaded_final(manager)
    local e=oxrmp_episode
    return e and e.manager==manager and manager==surge_manager and e.from_load and e.end_loaded and not e.spent and
        manager.loaded and not manager.started and manager.finished
end
local function oxrmp_cop_end_begin(manager)
    local e=oxrmp_episode
    if e and e.manager==manager then
        e.end_loaded=e.from_load and not e.spent and manager.loaded and manager.started and not manager.finished and not manager.ui_disabled
    end
end
local function oxrmp_cop_lookup(manager, original)
    if oxrmp_surge_watch or not oxrmp_episode or oxrmp_episode.manager~=manager or not level or
       type(level.oxrmp_cop_surge_event)~='function' then return original(), nil end
    if oxrmp_loaded_final(manager) then
        if type(level.oxrmp_cop_loaded_final_ready)~='function' or level.oxrmp_cop_loaded_final_ready()~=1 then return original(), nil end
    elseif level.oxrmp_surge_party_active()~=1 then return original(), nil end
    local w={manager=manager}
    oxrmp_surge_watch=w
    local ok, result=pcall(original)
    oxrmp_surge_watch=nil
    if not ok then error(result,0) end
    return result,w.roster
end
local function oxrmp_cop_event(manager, roster, phase, final)
    local e=oxrmp_episode
    local restored=final and oxrmp_loaded_final(manager)
    if not e or e.manager~=manager or manager~=surge_manager or (not restored and (not manager.started or manager.finished)) or
       e.spent or (not final and not roster) or not level or type(level.oxrmp_cop_surge_event)~='function' or oxrmp_sequence>=4294967295 then return end
    if final then e.spent=true; e.end_loaded=false
    elseif manager.ui_disabled or type(phase)~='number' or phase<141 or phase>=190 then return end
    oxrmp_sequence=oxrmp_sequence+1
    pcall(function()
        level.oxrmp_cop_surge_event(roster or '',oxrmp_sequence,phase,final)
    end)
end
)LUA";
inline constexpr std::string_view cover_result_first=R"LUA(                oxrmp_cop_cover_result(self,v,sect)
)LUA";
inline constexpr std::string_view cover_result_nearest=R"LUA(                    oxrmp_cop_cover_result(self,v,sect)
)LUA";
inline constexpr std::string_view cover_result_last=R"LUA(                oxrmp_cop_cover_result(self,hides[1],sect)
)LUA";
inline constexpr std::string_view capture=R"LUA(        oxrmp_cop_roster(self,hides)
)LUA";
inline constexpr std::string_view lookup_names=R"LUA(, oxrmp_cop_raw)LUA";
inline constexpr std::string_view lookup_before=R"LUA(oxrmp_cop_lookup(self, function() return )LUA";
inline constexpr std::string_view lookup_after=R"LUA( end))LUA";
inline constexpr std::string_view event=R"LUA(            oxrmp_cop_event(self,oxrmp_cop_raw,diff_sec,false)
)LUA";
// Observed once after the original stock update's phase branches.
inline constexpr std::string_view rumble_before=R"LUA(        local oxrmp_rumble_was_active=self.blowout_sound
)LUA";
inline constexpr std::string_view phase=R"LUA(        if self==surge_manager and level and type(level.oxrmp_cop_phase_observed)=='function' then
            pcall(function() level.oxrmp_cop_phase_observed(diff_sec,self.started and not self.finished,self.task_given,self.blowout_sound,self.effector_set,self.second_message_given,self.ui_disabled,oxrmp_rumble_was_active) end)
        end
)LUA";
inline constexpr std::string_view reset=R"LUA(        oxrmp_episode={manager=self,spent=false}
)LUA";
inline constexpr std::string_view end_begin=R"LUA(    oxrmp_cop_end_begin(self)
)LUA";
inline constexpr std::string_view final=R"LUA(    oxrmp_cop_event(self,oxrmp_cop_raw,0,true)
)LUA";
inline constexpr std::string_view restored=R"LUA(    -- Stock load has read both start and final-applied fields. Never replay a final already settled in the save.
    oxrmp_episode=nil
    if self.started and not self.finished and not self.ui_disabled and self.inited_time then oxrmp_episode={manager=self,spent=false,from_load=true} end
)LUA";
inline constexpr std::string_view host_in=R"LUA(        if oxrmp_surge_watch then oxrmp_surge_watch.host_covered=true; oxrmp_surge_watch.nearest=cover_id end
)LUA";
inline constexpr std::string_view host_out=R"LUA(        if oxrmp_surge_watch then oxrmp_surge_watch.host_covered=false; oxrmp_surge_watch.nearest=cover_id end
)LUA";
constexpr int phase_native_line=469;
constexpr int native_line=275,update_line=408,final_line=728;
constexpr int loaded_ready_line=257,loaded_lookup_line=727,loaded_end_line=571;
// Exact appended stock task wrappers, validated against the installed
// vanilla manager. They are read-only and never enter a surge damage lane.
constexpr int task_native_line=984,task_descr_line=988,task_target_line=993;
inline constexpr std::array<Insertion,20> additions{{
    {2995,UINT64_C(0xab49e134ce061f30),cop_observer},
    {3154,UINT64_C(0x3138d3178999248),capture},
    {3314,UINT64_C(0x423cedc73531d340),cover_result_first},
    {3863,UINT64_C(0x0a3508a34efdcf02),cover_result_nearest},
    {4228,UINT64_C(0xfc7cb3ccc1ce25fe),cover_result_last},
    {5431,UINT64_C(0xd03122e94ed777b8),rumble_before},
    {5514,UINT64_C(0x9f484ed6fcdb8927),lookup_names},
    {5517,UINT64_C(0x3689849680746d3),lookup_before},
    {5541,UINT64_C(0xb1a838a5e9357139),lookup_after},
    {7067,UINT64_C(0xbd1a2878b45bfb3d),event},
    {9713,UINT64_C(0x4da56c94479e0585),phase},
    {10494,UINT64_C(0xe430b387bacda26a),reset},
    {11691,UINT64_C(0x20016ec2fa4ecf8a),end_begin},
    {17126,UINT64_C(0x818a8f4d7f7d2cf8),lookup_names},
    {17129,UINT64_C(0x591106e189c7aaac),lookup_before},
    {17153,UINT64_C(0xbb411778225e13d2),lookup_after},
    {17155,UINT64_C(0xdcb4de3434732289),final},
    {21371,UINT64_C(0x37daf4c009aead84),restored},
    {21974,UINT64_C(0xc92307ffa439c7a3),host_in},
    {21996,UINT64_C(0xb57ae9e5362a7305),host_out},
}};
inline std::optional<std::string> adapt(std::string_view source,const Digest& digest,unsigned cover_sources=0){
    if(!matches(manager,source,digest)||cover_sources>31)return {};
    std::string out;out.reserve(source.size()+cop_observer.size()+wrappers.size()+1024);std::size_t last=0;
    for(const auto& i:additions){
        if(i.offset<last||i.offset<16||i.offset+16>source.size()||
           fingerprint(source.substr(i.offset-16,32))!=i.context)return {};
        out.append(source.data()+last,i.offset-last);
        if(cover_sources&&i.text==cop_observer){
            // Same physical Lua lines in both modes; only exact extra
            // installed source pins can switch the optional observer on.
            std::string enabled(i.text);const auto label=std::string_view("local oxrmp_cover_pinned = ");
            const auto at=enabled.find(label);if(at==std::string::npos||enabled[at+label.size()]!='0')return {};
            enabled.replace(at+label.size(),1,std::to_string(cover_sources));out+=enabled;
        }else out.append(i.text.data(),i.text.size());
        last=i.offset;
    }
    out.append(source.data()+last,source.size()-last);out.append(wrappers.data(),wrappers.size());return out;
}
}
