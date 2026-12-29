// Included in stock_task_grant's anonymous namespace after the exact
// native-manager and existing task_info binding observers.
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
namespace zone=stock_story_zone::detail;
struct Waiting {
    GuestClaim guest;std::string flag;std::uint64_t received{};
    Cursor cursor;Clock::time_point at;std::vector<Root> observed;
};
std::vector<Waiting>& waiting(){static thread_local std::vector<Waiting> entries;return entries;}
bool owner_current(const Waiting& entry,const Scope& now,Clock::time_point tick){
    if(!entry.guest.live()||!(entry.cursor.scope==now)||!(entry.guest.story==now.story)||!g_actor||g_actor!=now.story.actor||
       tick<entry.at||tick-entry.at>=std::chrono::seconds(30))return false;
    if(!g_actor->m_known_info_registry||!g_ai_space||!ai().get_alife())return false;
    const auto& ir=ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr));
    if(g_actor->m_known_info_registry->registry().objects_ptr()!=stock_quest::owner_rows(ir))return false;
    return true;
}
bool current(const Waiting& entry,const Scope& now,Clock::time_point tick){
    if(!owner_current(entry,now,tick))return false;
    INFO_DATA d;return g_actor->GetInfo(entry.flag.c_str(),d)&&d.receive_time==entry.received;
}
bool same_claimant(const GuestClaim& a,const GuestClaim& b){
    return a.story==b.story&&a.member==b.member&&a.peer==b.peer&&a.lease.same(b.lease)&&a.actor.same(b.actor)&&
        a.scene.same(b.scene)&&a.owner.same(b.owner);
}
// The three inner task frames are already checked at this exact call. Bind
// their enclosing effect and switch frames to the live restrictor as well.
bool grant_frames(lua_State* vm,lua_Debug& effect,lua_Debug& pick,lua_Debug& change){
    string_path logic{},idle{};if(!FS.update_path(logic,"$game_scripts$","xr_logic.script",false)||
        !FS.update_path(idle,"$game_scripts$","sr_idle.script",false))return false;
    const auto l=std::string("@")+logic,i=std::string("@")+idle;unsigned n=0;
    for(int depth=0;depth<18;++depth){
        lua_Debug f{};if(!lua_getstack(vm,depth,&f)||!lua_getinfo(vm,"Sl",&f)||!f.what||!f.source)return false;
        if(!std::strcmp(f.what,"C"))continue;
        switch(++n){
        case 3:effect=f;break;
        case 4:if(l!=f.source||f.linedefined!=567||f.currentline!=653||f.lastlinedefined!=678)return false;pick=f;break;
        case 5:if(l!=f.source||f.linedefined!=720||f.currentline!=767||f.lastlinedefined!=817)return false;change=f;break;
        case 6:return i==f.source&&f.linedefined==17&&f.currentline==26&&f.lastlinedefined==29;
        default:break;
        }
    }
    return false;
}
bool actual_row(lua_State* vm,const index::Rule& r,const Waiting& claim,std::string_view task){
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_Debug effect{},pick{},change{};if(!lua_checkstack(vm,200)||lua_gethook(vm)||!grant_frames(vm,effect,pick,change))return false;
    const auto st=zone::local_at(vm,change,"st"),c=zone::local_at(vm,change,"c"),logic=zone::local_at(vm,change,"l"),
               n=zone::local_at(vm,change,"n"),owner=zone::local_at(vm,change,"npc"),actor=zone::local_at(vm,change,"actor"),
               id=zone::local_at(vm,change,"npc_id"),row=zone::local_at(vm,pick,"cond"),set=zone::local_at(vm,pick,"infop"),
               condlist=zone::local_at(vm,pick,"condlist"),met=zone::local_at(vm,pick,"infop_conditions_met"),params=zone::local_at(vm,effect,"p"),
               ordinal=zone::local_at(vm,pick,"inum");
    if(!st||!c||!logic||!n||!owner||!actor||!id||!row||!set||!condlist||!met||!params||!ordinal||lua_type(vm,ordinal)!=LUA_TNUMBER||
       !zone::field(vm,st,"scheme","sr_idle")||!zone::field(vm,st,"section",r.section)||!zone::field(vm,c,"name",r.key)||
       !zone::plain(vm,c,2)||!zone::same_field(vm,st,"logic",logic)||!zone::same_field(vm,st,"npc",owner)||
       !zone::same_field(vm,c,"condlist",condlist)||!zone::plain(vm,condlist,1)||!zone::plain(vm,row,3)||
       !lua_isboolean(vm,met)||!lua_toboolean(vm,met)||!lua_istable(vm,logic)||lua_type(vm,id)!=LUA_TNUMBER||lua_type(vm,n)!=LUA_TNUMBER)return false;
    const auto nn=lua_tonumber(vm,n),nid=lua_tonumber(vm,id);if(!(nn>=1&&nn<=256&&nid>=1&&nid<65535)||int(nn)!=nn||int(nid)!=nid)return false;
    lua_rawgeti(vm,logic,int(nn));if(!lua_rawequal(vm,-1,c))return false;lua_rawgeti(vm,condlist,1);if(!lua_rawequal(vm,-1,row))return false;
    auto* zoneobj=dynamic_cast<CSpaceRestrictor*>(Level().Objects.net_Find(u16(nid)));
    if(!zoneobj||!zoneobj->cName().c_str()||!Level().name().c_str()||!stock_task_party::detail::zone_current(*zoneobj,
          {"",Level().name().c_str(),zoneobj->cName().c_str()})||
       !zone::wrapper(vm,owner,zoneobj->OXRMP_ExistingLuaGameObject())||!zone::wrapper(vm,actor,g_actor->OXRMP_ExistingLuaGameObject()))return false;
    const auto pa=zone::local_at(vm,pick,"actor"),pn=zone::local_at(vm,pick,"npc"),ea=zone::local_at(vm,effect,"actor"),en=zone::local_at(vm,effect,"obj");
    if(!pa||!pn||!ea||!en||!lua_rawequal(vm,pa,actor)||!lua_rawequal(vm,pn,owner)||!lua_rawequal(vm,ea,actor)||!lua_rawequal(vm,en,owner))return false;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);if(!zone::raw(vm,globals,"db"))return false;const int db=lua_gettop(vm);
    if(!zone::same_field(vm,db,"actor",actor)||!zone::raw(vm,db,"storage")||!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,int(nid));const int storage=lua_gettop(vm);
    const auto& file=index::sources[r.source];
    if(!zone::same_field(vm,storage,"sr_idle",st)||!zone::field(vm,storage,"active_scheme","sr_idle")||
       !zone::field(vm,storage,"active_section",r.section)||!zone::field(vm,storage,"ini_filename",file.path)||!zone::raw(vm,st,"ini"))return false;
    const int ini_at=lua_gettop(vm);using namespace luabind::detail;
    if(!zone::same_field(vm,storage,"ini",ini_at)||lua_type(vm,ini_at)!=LUA_TUSERDATA||lua_objlen(vm,ini_at)!=sizeof(object_rep))return false;
    const auto* obj=get_instance(vm,ini_at);const auto* cls=obj?obj->crep():nullptr;
    if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return false;
    // The exact Lua class was checked above. Read its public const
    // CInifile base only after section/line existence checks; the Lua
    // CScriptIniFile::r_string wrapper is nonconst in the pinned engine.
    const CInifile* ini=static_cast<const CScriptIniFile*>(obj->get_instance(registered_class<CScriptIniFile>::id).first);
    string_path path{};if(!ini||!ini->fname()||!FS.update_path(path,"$game_config$",file.path,false)||zone::path_key(path)!=zone::path_key(ini->fname())||
       !ini->section_exist(r.section)||!ini->line_exist(r.section,r.key)||!original_surge_task::cop_resource("$game_config$",file.path,file.pin))return false;
    const char* text=ini->r_string(r.section,r.key);const auto cfg=text?authored_row(text,claim.flag,task,r.section):std::nullopt;
    if(!cfg||(!cfg->destination.empty()&&cfg->destination!="never"&&!ini->section_exist(cfg->destination.c_str()))||
       !zone::field(vm,row,"section",cfg->destination)||!zone::flags(vm,row,"infop_check",cfg->required)||
       !stock_task_shared_effect::exact_shape(vm,row,cfg->effects)||lua_tonumber(vm,ordinal)!=cfg->selected+1||
       !zone::raw(vm,row,"infop_set"))return false;
    const int effects=lua_gettop(vm);if(!zone::plain(vm,effects,unsigned(cfg->effects.size())))return false;
    lua_rawgeti(vm,effects,int(cfg->selected+1));
    if(!lua_rawequal(vm,-1,set)||!zone::plain(vm,set,3)||!zone::field(vm,set,"func","give_task")||
       !zone::same_field(vm,set,"params",params)||!zone::raw(vm,set,"expected")||!lua_isboolean(vm,-1)||!lua_toboolean(vm,-1)||!zone::plain(vm,params,1))return false;
    lua_rawgeti(vm,params,1);if(!zone::text(vm,-1,task))return false;
    return true;
}
void observe(const Proof& proof){
    if(waiting().empty()||!zone::owner_ready()||!GEnv.ScriptEngine||!original_surge_task::cop_resource("$game_scripts$","xr_logic.script",stock_story_zone::logic)||
       !original_surge_task::cop_resource("$game_scripts$","sr_idle.script",stock_story_zone::idle))return;
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return;
    Waiting* witness=nullptr;
    for(auto& q:waiting()){
        if(!current(q,proof.scope,Clock::now())||q.observed.size()>=8)continue;
        const auto key=original_surge_task::fingerprint(q.flag);
        for(const auto& r:index::rules)if(key==r.trigger&&actual_row(vm,r,q,proof.root.id)){
            // Multiple flags from the same confirmed guest can satisfy
            // this exact original conjunction. Never choose between
            // different members' independently live claims.
            if(witness&&!same_claimant(witness->guest,q.guest))return;
            if(!witness)witness=&q;
            break;
        }
    }
    if(witness&&std::none_of(witness->observed.begin(),witness->observed.end(),[&](const auto& root){return root==proof.root;}))
        witness->observed.push_back(proof.root);

}
#endif
