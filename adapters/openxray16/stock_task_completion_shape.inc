// Included next to the stock task manager root inspector, not a Lua API.
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
namespace comp=stock_task_completion;
namespace zs=stock_story_zone::detail;
bool exact_completion_shape(lua_State* vm,int active,int task,const comp::Recipe& r){
    if(!orig::member(vm,task,"reward_money")||!zs::plain(vm,lua_gettop(vm),0)||
       !orig::member(vm,task,"reward_item")||!zs::plain(vm,lua_gettop(vm),0)||
       !orig::member(vm,task,"condlist")||!lua_istable(vm,-1))return false;
    const int list=lua_gettop(vm);if(lua_getmetatable(vm,list)){lua_pop(vm,1);return false;}
    unsigned rows=0,terminal=0;lua_pushnil(vm);
    while(lua_next(vm,list)){
        const int branch=lua_gettop(vm);if(++rows>64||lua_type(vm,branch-1)!=LUA_TNUMBER||!lua_istable(vm,branch))return false;
        const auto key=lua_tonumber(vm,branch-1);
        if(!(key>=0&&key<64)||unsigned(key)!=key)return false;
        const auto n=lua_objlen(vm,branch);if(!n||n>32||!zs::plain(vm,branch,unsigned(n)))return false;
        for(unsigned j=1;j<=n;++j){
            lua_rawgeti(vm,branch,int(j));const int row=lua_gettop(vm);
            if(!zs::plain(vm,row,3)||!zs::raw(vm,row,"section")||lua_type(vm,-1)!=LUA_TSTRING)return false;
            const bool complete=zs::text(vm,-1,"complete");lua_pop(vm,1);
            if(complete){
                if(unsigned(key)!=r.slot||j!=1||n!=1||++terminal!=1||
                   !zs::flags(vm,row,"infop_check",r.requirements)||!stock_task_shared_effect::exact_shape(vm,row,r.completion_effects))return false;
            }
            lua_settop(vm,branch);
        }
        lua_pop(vm,1);
    }
    if(terminal!=1||!orig::member(vm,task,"on_complete"))return false;
    const int world=lua_gettop(vm);
    if(r.world_effects.empty()){if(!zs::plain(vm,world,0))return false;}
    else{
        if(!zs::plain(vm,world,1))return false;lua_rawgeti(vm,world,1);
        const int row=lua_gettop(vm);
        if(!zs::plain(vm,row,3)||!zs::field(vm,row,"section","")||!zs::flags(vm,row,"infop_check",{})||
           !stock_task_shared_effect::exact_shape(vm,row,r.world_effects))return false;
    }
    // Qualify the active original CRandomTask's live merged task ini and
    // the CGeneralTask's exact same ini. Source pins alone are not authority.
    if(!orig::member(vm,active,"task_ini"))return false;const int at=lua_gettop(vm);
    if(!orig::member(vm,task,"task_ini")||!lua_rawequal(vm,at,-1)||lua_type(vm,at)!=LUA_TUSERDATA||
       lua_objlen(vm,at)!=sizeof(luabind::detail::object_rep))return false;
    using namespace luabind::detail;
    const auto* obj=get_instance(vm,at);const auto* cls=obj?obj->crep():nullptr;
    if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return false;
    // The exact Lua class was checked above. Read its public const
    // CInifile base only after section/line existence checks; the Lua
    // CScriptIniFile::r_string wrapper is nonconst in the pinned engine.
    const CInifile* ini=static_cast<const CScriptIniFile*>(obj->get_instance(registered_class<CScriptIniFile>::id).first);
    string_path path{};if(!ini||!ini->fname()||!FS.update_path(path,"$game_config$","misc\\task_manager.ltx",false)||
        zs::path_key(path)!=zs::path_key(ini->fname())||!ini->section_exist(r.task.c_str()))return false;
    const auto equals=[&](const char* key,const std::string& expected){
        if(!ini->line_exist(r.task.c_str(),key))return expected.empty();const char* result=ini->r_string(r.task.c_str(),key);
        return result&&comp::src::compact(result)==expected;
    };
    const auto key="condlist_"+std::to_string(r.slot);
    if(!equals(key.c_str(),r.condition)||!equals("on_complete",r.on_complete)||ini->line_exist(r.task.c_str(),"reward_money")||
       ini->line_exist(r.task.c_str(),"reward_item"))return false;
    return true;
}
#endif
