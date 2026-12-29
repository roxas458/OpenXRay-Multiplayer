#pragma once
#include "stock_story_zone_native.hpp"
#include "stock_task_shared_effect_native.hpp"
// Only the two exact original late Pripyat progression restrictors. The
// stock condlist remains the sole owner of flags, saving, departure timer,
// cutscene and ending. No stage, inventory, scene, or coordinate is written.
namespace oxrmp::stock_finale_zone {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace zone=stock_story_zone::detail;
namespace meta=stock_story_zone;
namespace effect=stock_dynamic_reward::source;
using Anchor=meta::FinaleAnchor;
struct Check{std::string value;bool required{},physical{};};
struct Row{std::string next;std::vector<Check> checks;std::vector<effect::Effect> effects;};
inline std::optional<std::vector<Row>> describe(const Anchor& anchor,std::string_view raw){
    const auto compact=effect::compact(raw);if(compact.empty()||compact.size()>1024||original_surge_task::fingerprint(compact)!=anchor.compact_stamp)return {};
    std::string_view text(compact);if(std::string_view(anchor.key)=="on_value"){
        if(text.substr(0,2)!="0|")return {};text.remove_prefix(2);
    }
    std::vector<Row> rows;unsigned physical=0;
    while(!text.empty()){
        if(rows.size()>=2)return {};const auto comma=text.find(',');auto body=text.substr(0,comma);Row row;
        if(body.empty())return {};
        if(body.front()=='{'){
            const auto end=body.find('}');if(end==body.npos||end<2)return {};auto checks=body.substr(1,end-1);body.remove_prefix(end+1);
            while(!checks.empty()){
                if(row.checks.size()>=5)return {};const char sign=checks.front();checks.remove_prefix(1);Check check;
                if(sign=='+'||sign=='-'){
                    const auto stop=checks.find_first_of("+-=!");const auto value=checks.substr(0,stop);if(!effect::identifier(value))return {};
                    check={std::string(value),sign=='+',false};checks.remove_prefix(value.size());
                }else if(sign=='='||sign=='!'){
                    const std::string prefix="actor_in_zone("+std::string(anchor.zone)+")";
                    if(checks.substr(0,prefix.size())!=prefix||++physical!=1)return {};
                    checks.remove_prefix(prefix.size());check={anchor.zone,sign=='=',true};
                }else return {};
                row.checks.push_back(std::move(check));
            }
        }
        const auto start=body.find('%');const auto dest=body.substr(0,start);
        if(dest.size()>128||dest.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_@")!=dest.npos)return {};
        row.next=std::string(dest);
        const auto actions=effect::effect_list(start==body.npos?std::string_view{}:body.substr(start),[](const effect::Effect& e){
            return e.name=="scenario_autosave"&&e.has_params&&e.params.size()==1&&effect::identifier(e.params[0]);},3);
        if(!actions||(row.next.empty()&&actions->empty()))return {};row.effects=*actions;rows.push_back(std::move(row));
        if(comma==text.npos)break;text.remove_prefix(comma+1);if(text.empty())return {};
    }
    return physical==1?std::optional<std::vector<Row>>(std::move(rows)):std::nullopt;
}
inline bool shape(lua_State* vm,int list,const std::vector<Row>& rows){
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    if(!zone::plain(vm,list,unsigned(rows.size())))return false;
    for(std::size_t i=0;i<rows.size();++i){
        const auto& expected=rows[i];lua_rawgeti(vm,list,int(i+1));const int row=lua_gettop(vm);
        if(!zone::plain(vm,row,3)||!zone::field(vm,row,"section",expected.next)||!stock_task_shared_effect::exact_shape(vm,row,expected.effects)||
           !zone::raw(vm,row,"infop_check")||!zone::plain(vm,lua_gettop(vm),unsigned(expected.checks.size())))return false;
        const int checks=lua_gettop(vm);
        for(std::size_t j=0;j<expected.checks.size();++j){
            const auto& c=expected.checks[j];lua_rawgeti(vm,checks,int(j+1));const int check=lua_gettop(vm);
            if(!c.physical){
                if(!zone::plain(vm,check,2)||!zone::field(vm,check,"name",c.value)||!zone::raw(vm,check,"required")||!lua_isboolean(vm,-1)||bool(lua_toboolean(vm,-1))!=c.required)return false;
            }else{
                if(!zone::plain(vm,check,3)||!zone::field(vm,check,"func","actor_in_zone")||!zone::raw(vm,check,"expected")||!lua_isboolean(vm,-1)||
                   bool(lua_toboolean(vm,-1))!=c.required||!zone::raw(vm,check,"params")||!zone::plain(vm,lua_gettop(vm),1))return false;
                lua_rawgeti(vm,-1,1);if(!zone::text(vm,-1,c.value))return false;
            }
            lua_settop(vm,checks);
        }
        lua_settop(vm,row-1);
    }
    return true;
}
struct Stack{lua_Debug pick{},change{},caller{};bool timer{},value{};};
inline std::optional<Stack> frames(lua_State* vm){
    string_path logic{},idle{},timer{};if(!FS.update_path(logic,"$game_scripts$","xr_logic.script",false)||!FS.update_path(idle,"$game_scripts$","sr_idle.script",false)||
       !FS.update_path(timer,"$game_scripts$","sr_timer.script",false))return {};
    const std::string l=std::string("@")+logic,i=std::string("@")+idle,t=std::string("@")+timer;unsigned depth_lua=0;Stack out;
    for(int depth=0;depth<16;++depth){
        lua_Debug f{};if(!lua_getstack(vm,depth,&f)||!lua_getinfo(vm,"Sl",&f)||!f.what||!f.source)return {};
        if(!std::strcmp(f.what,"C"))continue;
        if(!depth_lua++){
            if(l!=f.source||f.currentline!=597||f.linedefined!=567||f.lastlinedefined!=678)return {};
            out.pick=f;continue;
        }
        if(depth_lua==2){
            if(t==f.source&&f.currentline==44&&f.linedefined==12&&f.lastlinedefined==47){out.timer=out.value=true;out.caller=f;return out;}
            if(l!=f.source||f.currentline!=767||f.linedefined!=720||f.lastlinedefined!=817)return {};
            out.change=f;continue;
        }
        out.caller=f;
        if(i==f.source&&f.currentline==26&&f.linedefined==17&&f.lastlinedefined==29)return out;
        if(t==f.source&&f.currentline==14&&f.linedefined==12&&f.lastlinedefined==47){out.timer=true;return out;}
        return {};
    }
    return {};
}
inline const Anchor* original_row(lua_State* vm,unsigned file,const CScriptGameObject* owner,const CScriptGameObject* actor,u16 id){
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    if(!lua_checkstack(vm,220)||lua_gethook(vm))return nullptr;
    auto stack=frames(vm);if(!stack)return nullptr;
    const int pc=zone::local_at(vm,stack->pick,"condlist"),pn=zone::local_at(vm,stack->pick,"npc"),pa=zone::local_at(vm,stack->pick,"actor"),
              cond=zone::local_at(vm,stack->pick,"cond"),infop=zone::local_at(vm,stack->pick,"infop"),
              outer=zone::local_at(vm,stack->pick,"n"),inner=zone::local_at(vm,stack->pick,"inum");
    if(!pc||!pn||!pa||!cond||!infop||!outer||!inner||!zone::wrapper(vm,pn,owner)||!zone::wrapper(vm,pa,actor)||
       !zone::field(vm,infop,"func","actor_in_zone"))return nullptr;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);if(!zone::raw(vm,globals,"db"))return nullptr;
    const int db=lua_gettop(vm);if(!zone::same_field(vm,db,"actor",pa)||!zone::raw(vm,db,"storage")||!lua_istable(vm,-1))return nullptr;
    lua_rawgeti(vm,-1,id);const int storage=lua_gettop(vm);const auto& source=meta::finale_files[file];
    const char* scheme=stack->timer?"sr_timer":"sr_idle";
    if(!zone::field(vm,storage,"ini_filename",source.file)||!zone::field(vm,storage,"active_scheme",scheme)||!zone::raw(vm,storage,scheme))return nullptr;
    const int st=lua_gettop(vm);if(!zone::field(vm,st,"scheme",scheme)||!zone::raw(vm,st,"npc")||!zone::wrapper(vm,lua_gettop(vm),owner))return nullptr;
    const Anchor* selected=nullptr;
    if(stack->value){
        const int v=zone::local_at(vm,stack->caller,"v"),k=zone::local_at(vm,stack->caller,"k"),time=zone::local_at(vm,stack->caller,"value_time");
        if(!v||!k||!time||lua_type(vm,k)!=LUA_TNUMBER||lua_tonumber(vm,k)!=1||lua_type(vm,time)!=LUA_TNUMBER||lua_tonumber(vm,time)!=0||
           !zone::raw(vm,st,"on_value")||!zone::plain(vm,lua_gettop(vm),1))return nullptr;
        lua_rawgeti(vm,-1,1);if(!lua_rawequal(vm,-1,v)||!zone::plain(vm,v,2)||!zone::same_field(vm,v,"state",pc)||!zone::raw(vm,v,"dist")||
           lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=0)return nullptr;
        for(const auto& a:meta::finale_anchors)if(a.file==file&&std::string_view(a.key)=="on_value"&&zone::field(vm,st,"section",a.start)&&zone::field(vm,storage,"active_section",a.start)){if(selected)return nullptr;selected=&a;}
    }else{
        const int src=zone::local_at(vm,stack->change,"st"),list=zone::local_at(vm,stack->change,"l"),c=zone::local_at(vm,stack->change,"c"),n=zone::local_at(vm,stack->change,"n"),
                  own=zone::local_at(vm,stack->change,"npc"),a0=zone::local_at(vm,stack->change,"actor");
        if(!src||!list||!c||!n||!own||!a0||!lua_rawequal(vm,src,st)||!lua_rawequal(vm,own,pn)||!lua_rawequal(vm,a0,pa)||
           !zone::same_field(vm,st,"logic",list)||!zone::plain(vm,c,2)||!zone::same_field(vm,c,"condlist",pc))return nullptr;
        for(const auto& a:meta::finale_anchors)if(a.file==file&&std::string_view(a.key)!="on_value"&&zone::field(vm,st,"section",a.start)&&
           zone::field(vm,storage,"active_section",a.start)&&zone::field(vm,c,"name",a.key)){if(selected)return nullptr;selected=&a;}
        if(!selected||!zone::plain(vm,list,selected->logic_lines))return nullptr;
        const auto index=zone::monster_index(vm,n,selected->logic_lines);if(!index)return nullptr;
        lua_rawgeti(vm,list,int(*index));if(!lua_rawequal(vm,-1,c))return nullptr;
    }
    if(!selected||!zone::raw(vm,st,"ini")||!zone::same_field(vm,storage,"ini",lua_gettop(vm)))return nullptr;
    const int at=lua_gettop(vm);using namespace luabind::detail;
    if(lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep))return nullptr;
    const auto* obj=get_instance(vm,at);const auto* cls=obj?obj->crep():nullptr;
    if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return nullptr;
    const CInifile* ini=static_cast<const CScriptIniFile*>(obj->get_instance(registered_class<CScriptIniFile>::id).first);
    string_path path{};if(!ini||!ini->fname()||!FS.update_path(path,"$game_config$",source.file,false)||zone::path_key(path)!=zone::path_key(ini->fname())||
       !ini->section_exist(selected->start)||ini->line_count(selected->start)!=selected->ini_lines||!ini->line_exist(selected->start,selected->key))return nullptr;
    const auto* actual=ini->r_string(selected->start,selected->key);const auto rows=actual?describe(*selected,actual):std::nullopt;
    if(!rows||!shape(vm,pc,*rows))return nullptr;
    const auto i=zone::monster_index(vm,outer,unsigned(rows->size()));if(!i)return nullptr;
    lua_rawgeti(vm,pc,int(*i));if(!lua_rawequal(vm,-1,cond)||!zone::raw(vm,cond,"infop_check"))return nullptr;
    const auto j=zone::monster_index(vm,inner,unsigned((*rows)[*i-1].checks.size()));if(!j||!(*rows)[*i-1].checks[*j-1].physical)return nullptr;
    lua_rawgeti(vm,-1,int(*j));if(!lua_rawequal(vm,-1,infop))return nullptr;
    return selected;
}
inline CSpaceRestrictor* target(const Anchor& anchor){
    if(Level().Objects.o_count()>8192)return nullptr;CSpaceRestrictor* found=nullptr;
    for(u32 n=0;n<Level().Objects.o_count();++n){
        auto* obj=smart_cast<CGameObject*>(Level().Objects.o_get_by_iterator(n));if(!obj||!obj->cName().c_str()||std::strcmp(obj->cName().c_str(),anchor.zone))continue;
        if(found)return nullptr;found=dynamic_cast<CSpaceRestrictor*>(obj);if(!found)return nullptr;
    }
    return found&&stock_task_party::detail::zone_current(*found,{"","pripyat",anchor.zone})?found:nullptr;
}
inline bool target_binding(lua_State* vm,const Anchor& anchor,const CSpaceRestrictor& actual){
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_pushvalue(vm,LUA_GLOBALSINDEX);return zone::raw(vm,lua_gettop(vm),"db")&&zone::raw(vm,lua_gettop(vm),"zone_by_name")&&
        zone::raw(vm,lua_gettop(vm),anchor.zone)&&zone::wrapper(vm,lua_gettop(vm),actual.OXRMP_ExistingLuaGameObject());
}
inline bool pins(const Anchor& a){
    using original_surge_task::cop_resource;using managed_shelter_native::cop_cover_callback;
    return cop_resource("$game_config$",meta::finale_files[a.file].file,meta::finale_files[a.file].pin)&&
       cop_resource("$game_scripts$","sr_idle.script",meta::idle)&&cop_resource("$game_scripts$","sr_timer.script",meta::finale_timer)&&
       cop_resource("$game_scripts$","xr_logic.script",meta::logic)&&cop_resource("$game_scripts$","utils.script",meta::utils)&&
       cop_resource("$game_scripts$","xr_conditions.script",original_surge_task::cop::cover_inputs[1].pin)&&
       cop_cover_callback("xr_conditions","actor_in_zone","xr_conditions.script",190,193)&&cop_cover_callback("utils","npc_in_zone","utils.script",566,568)&&
       cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678)&&cop_cover_callback("xr_logic","switch_to_section","xr_logic.script",682,710);
}
#endif
inline int party_inside(const CScriptGameObject* script_owner,const CScriptGameObject* script_actor)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!script_owner||!script_actor||!g_pGameLevel||!g_actor||!native::is_host()||!native::shared_campaign()||
           !Level().name().c_str()||std::strcmp(Level().name().c_str(),"pripyat"))return 0;
        auto* owner=dynamic_cast<CSpaceRestrictor*>(&script_owner->object());if(!owner||!owner->cName().c_str())return 0;
        unsigned file=0;for(;file<meta::finale_files.size();++file)if(!std::strcmp(owner->cName().c_str(),meta::finale_files[file].owner))break;
        if(file==meta::finale_files.size())return 0;
        // A campaign can continue with no guests. A prepared/pending/retiring
        // native group, unlike an empty session, does not turn into a solo
        // success or false predicate while its cohort is unavailable.
        const bool remote=native_guest_host_runtime::remote_manual_load_required();
        if(!remote&&native_guest_host_runtime::runtime().idle()&&native::sync_members().empty())return 0;
        if(!zone::owner_ready()||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
           script_actor!=g_actor->OXRMP_ExistingLuaGameObject()||script_owner!=owner->OXRMP_ExistingLuaGameObject()||
           !stock_task_party::detail::zone_current(*owner,{"","pripyat",meta::finale_files[file].owner}))return -1;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return -1;
        const auto* anchor=original_row(vm,file,script_owner,script_actor,owner->ID());
        if(!anchor||!pins(*anchor))return -1;auto* dest=target(*anchor);if(!dest||!target_binding(vm,*anchor,*dest)||!physics_world())return -1;
        const auto scene=g_pGameLevel;auto* host=g_actor;const auto epoch=native::connection_epoch();const auto world=native::ground_generation();
        const auto id=dest->ID(),oid=owner->ID();const auto born=dest->spawn_time(),owner_born=owner->spawn_time();
        const auto* entity=Level().Server->ID_to_entity(id);const auto* native_owner=Level().Server->ID_to_entity(oid);
        const auto pos=host->Position();const auto step=physics_world()->StepsNum();
        if(!epoch||!world||!entity||!native_owner||!step||!_valid(pos))return -1;
        const auto still=[&]{return managed_shelter_native::original_surge_host_ready()&&!party_rollback::recovery_required()&&scene==g_pGameLevel&&host==g_actor&&
            epoch==native::connection_epoch()&&world==native::ground_generation()&&physics_world()&&physics_world()->StepsNum()==step&&
            managed_sleep_zone::detail::same_position(host->Position(),pos)&&Level().Objects.net_Find(id)==dest&&Level().Server->ID_to_entity(id)==entity&&
            Level().Objects.net_Find(oid)==owner&&Level().Server->ID_to_entity(oid)==native_owner&&dest->spawn_time()==born&&owner->spawn_time()==owner_born;};
        if(!still())return -1;bool all=managed_sleep_zone::detail::inside(*dest,pos),any=all,malformed=false;unsigned visited=0;
        const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            if(!still()||++visited>bootstrap::max_managed_guests||!lease.alive()||lease.session()!=epoch||lease.world()!=world||!native_guest_actor::valid(pose)||
               pose.world!=world||guest.ID()!=pose.id||cse.ID!=pose.id||&guest==host||guest.spatial.node_ptr||guest.getDestroy()||!guest.g_Alive()||!cse.g_Alive()||
               !solved.step||solved.step!=step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||!managed_sleep_zone::detail::same_solved_position(guest.Position(),pose)){malformed=true;return;}
            const bool inside=managed_sleep_zone::detail::inside(*dest,guest.Position());all=all&&inside;any=any||inside;
        };
        bool complete=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(remote){
            if(!native_guest_host_runtime::runtime().idle())return -1;
            complete=native_guest_host_runtime::remote_pending::native_owner().visit_zone_party([&](native_guest::Registry&,const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){inspect(guest,cse,lease,pose,solved,true);});
        }else
#endif
        complete=native_guest_host_runtime::visit_managed_sensory_party(inspect);
        if(!complete||malformed||!visited||!still()||target(*anchor)!=dest||!target_binding(vm,*anchor,*dest)||original_row(vm,file,script_owner,script_actor,oid)!=anchor)return -1;
        return (meta::finale_files[file].all?all:any)?1:2;
    }catch(...){return -1;}
#else
    (void)script_owner;(void)script_actor;return 0;
#endif
}
}
