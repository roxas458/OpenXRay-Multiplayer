#pragma once
#include "cop_medusa_script.hpp"
#include "alife_simulator.h"
#include "ai_space.h"
#include <iterator>
#include "alife_object_registry.h"
#include "object_factory.h"
#include <set>

// Exact original mounted CoP public S_FOOD / AMMO_S creation and actor item-take
// admission. Only private source hashes, byte offsets and actual loaded
// prototype witnesses. No game script body or asset is redistributed.
// No original Lua callback is invoked to test eligibility.
namespace oxrmp::ground_native::cop_host_credit {
using namespace cop_supply;
inline constexpr Pin inputs[]={
    cop_supply::inputs[0],cop_supply::inputs[1],cop_supply::inputs[2],cop_supply::inputs[3],
    {"utils.script",22087,UINT64_C(0xf91d80eac3ead2e9),{{0x08,0xa1,0x3b,0x41,0x60,0xce,0xd7,0x15,0x0c,0x29,0x39,0x7e,0x33,0xbe,0x42,0xdd,0x3a,0x5c,0x03,0xe2}}},
    {"bind_stalker.script",19492,UINT64_C(0xb0750cee449de13d),{{0x79,0x17,0x76,0xde,0x47,0x4f,0x3f,0x94,0x54,0x0f,0xf2,0xe5,0x80,0x50,0x18,0x7c,0x2e,0xc8,0x76,0xe7}}}
};
enum Leaf : unsigned{ctor,registration,story_check,treasure_register,treasure_take,actor_take,clsid_get,artefact_check,cfg_string,ammo_ctor,ammo_registration,outfit_ctor,outfit_registration,echo_ctor,echo_registration,carrier_ctor,carrier_registration,wgl_ctor,wgl_registration,gear_stats,printf_empty,leaf_count};
struct Original{cop_medusa::Original registries;std::array<Bytes,leaf_count> leaf;lua_CFunction pairs{};};
inline std::optional<Original> installed()noexcept{
    try{
        const auto registries=cop_medusa::installed();if(!registries||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
        std::array<std::string,std::size(inputs)> source;
        for(std::size_t n=0;n<source.size();++n){
            const auto& pin=inputs[n];string_path file{};
            if(!FS.update_path(file,"$game_scripts$",pin.name,false))return {};
            const auto* desc=FS.GetFileDesc(file);if(!desc||desc->size_real!=pin.length||!desc->size_compressed)return {};
            struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
            if(!in.p||in.p->length()!=pin.length||!in.p->pointer())return {};
            const auto* bytes=static_cast<const u8*>(in.p->pointer());u64 hash=UINT64_C(14695981039346656037);
            for(std::size_t i=0;i<pin.length;++i){hash^=bytes[i];hash*=UINT64_C(1099511628211);}
            if(hash!=pin.stamp||crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.length))!=pin.sha)return {};
            source[n].assign(reinterpret_cast<const char*>(bytes),pin.length);
        }
        struct Slice{unsigned file;std::size_t begin,end;const char* prefix;unsigned captures;};
        constexpr Slice slices[]={
            {0,12620,12650,"return function(self,section) super(section)",0},
            {0,12689,12918,"return function(self)",0},
            {1,2758,3609,"return function(se_obj)",0},
            {2,2388,2841,"return function(self,se_obj)",0},
            {2,6733,7374,"return function(self,obj_id)",0},
            {5,5852,6573,"return function(self,obj)",0},
            {3,7219,7279,"return function(npc)",0},
            {3,10708,10793,"local artefact_classes;return function(object,class_id)",1},
            {4,4770,5447,"return function(char_ini,section,field,object,mandatory,gulag_name,default_val)",0},
            {0,10992,11022,"return function(self,section) super(section)",0},
            {0,11058,11294,"return function(self)",0},
            {0,213,243,"return function(self,section) super(section)",0},
            {0,279,759,"local registred_items;return function(self)",1},
            {0,15758,15788,"return function(self,section) super(section)",0},
            {0,15826,16299,"local registred_items;return function(self)",1},
            {0,5323,5353,"return function(self,section) super(section)",0},
            {0,5399,5880,"local registred_items;return function(self)",1},
            {0,6379,6409,"return function(self,section) super(section)",0},
            {0,6460,6946,"local registred_items;return function(self)",1},
            {0,16727,16854,"local registred_items;return function()",1}
        };
        static_assert(std::size(slices)==printf_empty);
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};Original out{*registries,{},nullptr};
        for(unsigned n=0;n<std::size(slices);++n){
            const auto& item=slices[n];const auto& text=source[item.file];
            if(item.begin>=item.end||item.end>text.size()||item.end-item.begin>1024)return {};
            const auto body=std::string(item.prefix)+text.substr(item.begin,item.end-item.begin);
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_public_medkit_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            const auto value=code(scratch.vm,1,item.captures);if(!value)return {};out.leaf[n]=*value;
        }
        // Original pinned printf contains only comments, hence independent
        // empty vararg leaf. No original module/functions are executed.
        lua_settop(scratch.vm,0);constexpr char empty[]="return function(fmt,...) end";
        if(luaL_loadbuffer(scratch.vm,empty,sizeof(empty)-1,"=oxrmp_public_medkit_printf")||lua_pcall(scratch.vm,0,1,0))return {};
        const auto printf=code(scratch.vm,1,0,2u);if(!printf)return {};out.leaf[printf_empty]=*printf;
        lua_settop(scratch.vm,0);luaL_openlibs(scratch.vm);lua_getglobal(scratch.vm,"pairs");out.pairs=lua_tocfunction(scratch.vm,-1);
        return out.pairs?std::optional<Original>{std::move(out)}:std::nullopt;
    }catch(...){return {};}
}
inline bool exact(lua_State* vm,int fn,const Original& expected,Leaf leaf,const char* env){
    const auto value=code(vm,fn,(leaf==artefact_check||leaf==outfit_registration||leaf==echo_registration||leaf==carrier_registration||leaf==wgl_registration||leaf==gear_stats)?1u:0u,leaf==printf_empty?2u:0u);
    return value&&*value==expected.leaf[leaf]&&environment(vm,fn,env);
}
inline bool global_leaf(lua_State* vm,const Original& expected,const char* name,Leaf leaf){
    lua_pushvalue(vm,LUA_GLOBALSINDEX);if(!raw_member(vm,lua_gettop(vm),name))return false;
    return exact(vm,lua_gettop(vm),expected,leaf,nullptr);
}
inline bool module_leaf(lua_State* vm,const Original& expected,const char* space,const char* name,Leaf leaf){
    if(!module(vm,space)||!raw_member(vm,lua_gettop(vm),name))return false;return exact(vm,lua_gettop(vm),expected,leaf,space);
}
inline bool same_module(lua_State* vm,int fn,const char* name){
    if(!resolve(vm,fn,name))return false;const int resolved=lua_gettop(vm);
    return module(vm,name)&&lua_rawequal(vm,resolved,-1);
}
inline bool same_global(lua_State* vm,int fn,const char* name){
    if(!resolve(vm,fn,name))return false;const int resolved=lua_gettop(vm);
    lua_pushvalue(vm,LUA_GLOBALSINDEX);return raw_member(vm,lua_gettop(vm),name)&&lua_rawequal(vm,resolved,-1);
}
inline bool class_leaf(lua_State* vm,const luabind::detail::class_rep* cls,const Original& expected,const char* method,Leaf leaf,const char* env){
    if(!cls)return false;cls->get_table(vm);
    return raw_member(vm,lua_gettop(vm),method)&&exact(vm,lua_gettop(vm),expected,leaf,env);
}
inline bool native_or_inherited(lua_State* vm,const luabind::detail::class_rep& cls,const char* method){
    cls.get_table(vm);if(!raw_member(vm,lua_gettop(vm),method))return false;
    // No original Lua override of on_spawn/on_before_register on the
    // se_eatable class; inherited actual native hook remains stock.
    return lua_isnil(vm,-1)||(lua_iscfunction(vm,-1)&&luabind::detail::is_luabind_function(vm,-1));
}
inline bool registry_ids(lua_State* vm,int rows,const std::set<u16>& known,bool numeric_key){
    if(!plain(vm,rows))return false;unsigned count=0;lua_pushnil(vm);
    while(lua_next(vm,rows)){
        if(++count>65534)return false;
        const int id_at=numeric_key?-2:-1;
        if(lua_type(vm,id_at)!=LUA_TNUMBER)return false;
        const double id=lua_tonumber(vm,id_at);
        if(!std::isfinite(id)||id<0||id>=UINT16_MAX||id!=std::floor(id)||!known.count(static_cast<u16>(id)))return false;
        lua_pop(vm,1);
    }
    return true;
}
inline bool no_stale_story(lua_State* vm,const Original& expected,const std::set<u16>& known){
    const auto* cls=klass(vm,"story_objects","story_objects_registry");
    if(!cls||!module(vm,"story_objects")||!raw_member(vm,lua_gettop(vm),"get_story_objects_registry"))return false;
    const int getter=lua_gettop(vm);
    if(!original(vm,getter,expected.registries.story,3)||!environment(vm,getter,"story_objects"))return false;
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"story_obj_registry")||!exact_instance(vm,lua_gettop(vm),cls,"story_objects_registry"))return false;
    lua_getfenv(vm,lua_gettop(vm));const int fields=lua_gettop(vm);
    return raw_member(vm,fields,"story_id_by_id")&&registry_ids(vm,lua_gettop(vm),known,true)&&
        raw_member(vm,fields,"id_by_story_id")&&registry_ids(vm,lua_gettop(vm),known,false);
}
inline bool no_stale_treasure(lua_State* vm,const Original& expected,const std::set<u16>& known){
    const auto* cls=klass(vm,"treasure_manager","CTreasureManager");
    if(!cls||!module(vm,"treasure_manager")||!raw_member(vm,lua_gettop(vm),"get_treasure_manager"))return false;
    const int getter=lua_gettop(vm);
    if(!cop_medusa::exact_code(vm,getter,expected.registries,2)||!environment(vm,getter,"treasure_manager"))return false;
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"treasure_manager")||!exact_instance(vm,lua_gettop(vm),cls,"CTreasureManager"))return false;
    const int instance=lua_gettop(vm);
    if(!member(vm,instance,"register_item")||!exact(vm,lua_gettop(vm),expected,treasure_register,"treasure_manager"))return false;
    lua_settop(vm,instance);
    if(!member(vm,instance,"on_item_take"))return false;const int take=lua_gettop(vm);
    if(!exact(vm,take,expected,treasure_take,"treasure_manager")||!same_global(vm,take,"pairs"))return false;
    lua_settop(vm,instance);lua_getfenv(vm,instance);const int fields=lua_gettop(vm);
    if(!raw_member(vm,fields,"items_from_secrets")||!registry_ids(vm,lua_gettop(vm),known,true)||
       !raw_member(vm,fields,"secret_restrs")||!plain(vm,lua_gettop(vm)))return false;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);return raw_member(vm,lua_gettop(vm),"pairs")&&lua_tocfunction(vm,-1)==expected.pairs;
}
// The pinned outfit/detector registration has one local statistics
// table. Verify the actual same upvalue in the original debug stats()
// reader, its full plain integer shape, and never invoke either function.
inline bool registration_statistics(lua_State* vm,int registration,const Original& expected){
    const int top=lua_gettop(vm);const auto* up=lua_getupvalue(vm,registration,1);
    if(!up||std::strcmp(up,"registred_items")||!plain(vm,lua_gettop(vm)))return false;
    const int table=lua_gettop(vm);unsigned count=0;lua_pushnil(vm);
    while(lua_next(vm,table)){
        if(++count>8192||lua_type(vm,-2)!=LUA_TSTRING||lua_type(vm,-1)!=LUA_TNUMBER)return false;
        size_t length{};const char* name=lua_tolstring(vm,-2,&length);const auto value=lua_tonumber(vm,-1);
        if(!name||!length||length>128||std::strlen(name)!=length||!pSettings||!pSettings->section_exist(name)||
           !std::isfinite(value)||value<0||value>=INT32_MAX||std::floor(value)!=value)return false;
        lua_pop(vm,1);
    }
    if(!module(vm,"se_item")||!raw_member(vm,lua_gettop(vm),"stats"))return false;
    const int stats=lua_gettop(vm);
    if(!exact(vm,stats,expected,gear_stats,"se_item"))return false;
    const auto* other=lua_getupvalue(vm,stats,1);
    if(!other||std::strcmp(other,"registred_items")||!lua_rawequal(vm,table,-1))return false;
    lua_settop(vm,top);return true;
}
// Resolve the real inherited CSE_Abstract::section_name binding, even
// when a derived Luabind table does not copy inherited methods. Every
// intermediate explicit binding must be that SAME native function.
inline bool native_section_accessor(lua_State* vm,const luabind::detail::class_rep& alias,const luabind::detail::class_rep& native){
    const int top=lua_gettop(vm);lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw_member(vm,lua_gettop(vm),"cse_abstract")||lua_type(vm,-1)!=LUA_TUSERDATA||
       lua_objlen(vm,-1)!=sizeof(luabind::detail::class_rep))return false;
    const auto* expected=lua_touserdata(vm,-1);
    if(!lua_getmetatable(vm,-1)||!raw_member(vm,lua_gettop(vm),"__luabind_classrep")||
       !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return false;
    // The global userdata address is not proof of a constructed C++ class.
    // First match it through the already verified real native base graph.
    using Class=luabind::detail::class_rep;
    std::array<const Class*,24> seen{};std::size_t count=1;seen[0]=&native;const Class* abstract=nullptr;
    for(std::size_t i=0;i<count;++i){
        const auto* current=seen[i];
        if(!current||current->get_class_type()!=Class::cpp_class)return false;
        if(current==expected){
            if(!current->name()||std::strcmp(current->name(),"cse_abstract"))return false;
            abstract=current;continue;
        }
        for(const auto& base:current->bases()){
            if(!base.base)return false;
            if(std::find(seen.begin(),seen.begin()+count,base.base)!=seen.begin()+count)continue;
            if(count==seen.size())return false;seen[count++]=base.base;
        }
    }
    if(!abstract)return false;
    lua_settop(vm,top);abstract->get_table(vm);
    if(!raw_member(vm,lua_gettop(vm),"section_name")||!lua_iscfunction(vm,-1)||!luabind::detail::is_luabind_function(vm,-1))return false;
    const int fn=lua_gettop(vm);alias.get_table(vm);
    if(!raw_member(vm,lua_gettop(vm),"section_name")||(!lua_isnil(vm,-1)&&!lua_rawequal(vm,fn,-1)))return false;
    lua_settop(vm,fn);
    for(std::size_t i=0;i<count;++i){
        seen[i]->get_table(vm);
        if(!raw_member(vm,lua_gettop(vm),"section_name")||(!lua_isnil(vm,-1)&&!lua_rawequal(vm,fn,-1)))return false;
        lua_settop(vm,fn);
    }
    lua_settop(vm,top);return true;
}
struct Query{CGameObject* actor;const luabind::object* cb;const luabind::object* receiver;const Original* expected;const std::set<u16>* known;int food;bool ammo{},outfit{},echo{},carrier{},wgl{},ok{};};
inline int probe(lua_State* vm){
    auto* out=static_cast<Query*>(lua_touserdata(vm,1));if(!out||!out->actor||!out->expected||!out->known||!lua_checkstack(vm,128))return 0;
    const auto& exp=*out->expected;
    const bool gear=out->outfit||out->echo||out->carrier||out->wgl;
    const char* alias=out->outfit?"se_outfit":out->echo?"se_detector":out->wgl?"se_weapon_magazined_w_gl":out->carrier?"se_weapon_magazined":out->ammo?"se_ammo":"se_eatable";
    const char* base=out->outfit?"cse_alife_item_custom_outfit":out->echo?"cse_alife_item_detector":out->wgl?"cse_alife_item_weapon_magazined_w_gl":out->carrier?"cse_alife_item_weapon_magazined":out->ammo?"cse_alife_item_ammo":"cse_alife_item";
    const auto ctor_leaf=out->outfit?outfit_ctor:out->echo?echo_ctor:out->wgl?wgl_ctor:out->carrier?carrier_ctor:out->ammo?ammo_ctor:ctor;
    const auto register_leaf=out->outfit?outfit_registration:out->echo?echo_registration:out->wgl?wgl_registration:out->carrier?carrier_registration:out->ammo?ammo_registration:registration;
    const auto* cls=static_cast<const luabind::detail::class_rep*>(klass(vm,"se_item",alias));
    if(!cls||cls->bases().size()!=1)return 0;
    const auto* native=cls->bases().front().base;
    if(!native||native->get_class_type()!=luabind::detail::class_rep::cpp_class||!native->name()||std::strcmp(native->name(),base))return 0;
    lua_settop(vm,1);
    if(!class_leaf(vm,cls,exp,"__init",ctor_leaf,"se_item"))return 0;
    lua_settop(vm,1);
    cls->get_table(vm);if(!raw_member(vm,lua_gettop(vm),"on_register"))return 0;const int registration_fn=lua_gettop(vm);
    if(!exact(vm,registration_fn,exp,register_leaf,"se_item")||!resolve(vm,registration_fn,base)||
       lua_touserdata(vm,-1)!=native||!same_module(vm,registration_fn,"story_objects")||
       !same_module(vm,registration_fn,"treasure_manager")||!native_or_inherited(vm,*cls,"on_spawn")||
       !native_or_inherited(vm,*cls,"on_before_register")||!native_or_inherited(vm,*cls,"spawn_supplies")||
       !native_or_inherited(vm,*cls,"can_save")||!native_or_inherited(vm,*cls,"can_switch_online")||
       !native_or_inherited(vm,*cls,"used_ai_locations")||!native_or_inherited(vm,*cls,"redundant"))return 0;
    if(gear){
        if(!registration_statistics(vm,registration_fn,exp))return 0;
        // section_name is the native CSE accessor used by the stock stats
        // increment. No arbitrary script or substituted class method.
        if(!native_section_accessor(vm,*cls,*native))return 0;
    }
    lua_settop(vm,1);native->get_table(vm);
    if(!raw_member(vm,lua_gettop(vm),"on_register")||!lua_iscfunction(vm,-1)||!luabind::detail::is_luabind_function(vm,-1))return 0;
    lua_settop(vm,1);
    if(!module(vm,"story_objects")||!raw_member(vm,lua_gettop(vm),"check_spawn_ini_for_story_id"))return 0;
    const int story_fn=lua_gettop(vm);
    if(!exact(vm,story_fn,exp,story_check,"story_objects")||!same_module(vm,story_fn,"utils")||
       !resolve(vm,story_fn,"system_ini")||!lua_iscfunction(vm,-1)||
       !module_leaf(vm,exp,"utils","cfg_get_string",cfg_string))return 0;
    lua_settop(vm,1);
    if(!global_leaf(vm,exp,"get_clsid",clsid_get)||!global_leaf(vm,exp,"printf",printf_empty))return 0;
    lua_settop(vm,1);lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw_member(vm,lua_gettop(vm),"isArtefact"))return 0;const int fn=lua_gettop(vm);
    if(!exact(vm,fn,exp,artefact_check,nullptr))return 0;
    lua_settop(vm,fn);const auto* up=lua_getupvalue(vm,fn,1);
    if(!up||std::strcmp(up,"artefact_classes")||!plain(vm,lua_gettop(vm)))return 0;
    lua_pushinteger(vm,out->food);lua_rawget(vm,-2);
    if(!lua_isnil(vm,-1)&&(!lua_isboolean(vm,-1)||lua_toboolean(vm,-1)))return 0;
    lua_settop(vm,1);
    if(!no_stale_story(vm,exp,*out->known))return 0;
    lua_settop(vm,1);
    if(!no_stale_treasure(vm,exp,*out->known))return 0;
    lua_settop(vm,1);
    // Verify the exact callback actually registered on the canonical local
    // actor, not a symbol of the same name or an unrelated script receiver.
    auto* binder=out->actor->GetScriptBinderObject();
    const auto* actor_class=klass(vm,"bind_stalker","actor_binder");
    if(!binder||!binder->m_object||&binder->m_object->object()!=out->actor||!actor_class||
       !luabind::get_back_reference(vm,binder)||!exact_instance(vm,lua_gettop(vm),actor_class,"actor_binder"))return 0;
    const int actor=lua_gettop(vm);out->receiver->push(vm);
    if(!lua_rawequal(vm,actor,-1))return 0;out->cb->push(vm);const int callback=lua_gettop(vm);
    if(!exact(vm,callback,exp,actor_take,"bind_stalker")||!same_global(vm,callback,"printf")||
       !same_global(vm,callback,"isArtefact")||!same_module(vm,callback,"treasure_manager"))return 0;
    out->ok=true;return 0;
}
inline bool eligible(CGameObject& actor,const luabind::object& cb,const luabind::object& receiver,CLASS_ID cls)noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!g_ai_space||!g_ai_space->get_alife()||
           !g_object_factory||!cb.is_valid()||!receiver.is_valid())return false;
        const bool ammo=cls==xray::make_clsid("AMMO_S  "),outfit=cls==xray::make_clsid("E_STLK  "),echo=cls==xray::make_clsid("DET_SIMP");
        const bool wgl=cls==xray::make_clsid("WP_AK74 ");
        const bool carrier=cls==xray::make_clsid("WP_PM   ")||cls==xray::make_clsid("WP_HPSA ")||
            cls==xray::make_clsid("WP_LR300")||cls==xray::make_clsid("WP_SVD  ")||cls==xray::make_clsid("WP_SVU  ");
        if(!ammo&&!outfit&&!echo&&!carrier&&!wgl&&cls!=xray::make_clsid("S_FOOD  "))return false;
        const auto expected=installed();if(!expected)return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm)||cb.interpreter()!=vm||receiver.interpreter()!=vm)return false;
        // Every pre-existing registered story/treasure ID must still name a
        // real ALife row. A freshly allocated public ID then cannot inherit
        // stale script bookkeeping from an earlier object incarnation.
        std::set<u16> known;const auto& all=ai().alife().objects().objects();
        if(all.size()>UINT16_MAX)return false;
        for(const auto& row:all)if(!row.second||row.second->ID!=row.first||row.first==UINT16_MAX||!known.insert(row.first).second)return false;
        Query q{&actor,&cb,&receiver,&*expected,&known,object_factory().script_clsid(cls),ammo,outfit,echo,carrier,wgl,false};
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
        const auto result=lua_cpcall(vm,probe,&q);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !result&&q.ok;
    }catch(...){return false;}
}
}
