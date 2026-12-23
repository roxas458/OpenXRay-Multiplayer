// Included with pinned stock headers or a controlled test fixture. No factory
// registration, custom game section, allocation hook, Lua binding, or net verb.
namespace oxrmp::companion_native {
struct Inspect;
class TransientActor final : public CSE_ALifeCreatureActor {
    friend struct Inspect;
    bool dead_seen_=false; // incarnation never reopens after observed native death
    const companion::Authority born_=native::companion_authority();
    std::shared_ptr<companion::Incarnation> lifetime_=std::make_shared<companion::Incarnation>();
public:
    // Only a future trusted server factory, not a received section name, may
    // construct this fixed type. No such factory or stock section is installed.
    TransientActor():CSE_ALifeCreatureActor("oxrmp_companion"){
        m_bALifeControl=false;m_bDirectControl=false;
        s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
        m_flags.set(flCanSave,false);
    }
    TransientActor(const TransientActor&)=delete;
    TransientActor& operator=(const TransientActor&)=delete;
    bool can_save() const override {return false;} // stock actor unconditionally returns true
    void spawn_supplies() override {} // never synthesize stock actor supplies
};

// Only a denial decision. false means "not in this domain", NOT permission to
// take, release, transfer, spawn as child, or mutate an original campaign item.
inline bool blocks_ownership(const CSE_Abstract* from,const CSE_Abstract* to){
    return dynamic_cast<const TransientActor*>(from)||dynamic_cast<const TransientActor*>(to);
}
struct Inspect final {
    static std::optional<companion::Evidence> observe(xrServer& server,std::uint16_t id){
        if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel||Level().Server!=&server||
           !g_actor||g_actor->getDestroy()||!g_actor->getReady()||Level().CurrentControlEntity()!=g_actor||
           !ai().get_alife()||id==UINT16_MAX)return {};
        const auto authority=native::companion_authority();if(!authority.open())return {};
        auto& sim=ai().alife();
        auto* story=sim.graph().actor();auto* local=server.GetServerClient();
        if(!story||dynamic_cast<TransientActor*>(story)||!local||!local->flags.bLocal||!local->flags.bConnected||
           !story->owner||story->owner!=local||server.ID_to_client(local->ID)!=story->owner||story->owner->owner!=story||
           !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||story->ID==id||
           story->ID!=g_actor->ID()||Level().Objects.net_Find(story->ID)!=g_actor||
           sim.objects().object(story->ID,true)!=story||server.ID_to_entity(story->ID)!=story)return {};
        auto* c=dynamic_cast<TransientActor*>(server.ID_to_entity(id));
        if(!c||!(c->born_==authority)||c->ID!=id||c->owner!=local||sim.objects().object(id,true)||c->m_bALifeControl||
           c->m_bDirectControl||c->m_alife_simulator||c->can_save()||c->m_flags.is(c->flCanSave)||
           c->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||c->s_flags.is(M_SPAWN_OBJECT_LOCAL)||c->s_flags.is(M_SPAWN_OBJECT_PHANTOM)||
           c->ID_Parent!=UINT16_MAX||c->ID_Phantom!=UINT16_MAX||c->RespawnTime||!c->children.empty()||
           c->m_story_id!=INVALID_STORY_ID||c->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||c->m_tSpawnID!=ALife::_SPAWN_ID(-1))return {};
        if(!c->g_Alive()||!story->g_Alive())c->dead_seen_=true;
        if(c->dead_seen_)return {};
        static companion::Cohort cohort; // one host game-owner thread, weak lifetimes only
        return companion::Evidence(c->lifetime_,id,&server,story,authority,cohort,&still_valid);
    }
private:
    static bool still_valid(const companion::Evidence& old){
        if(!g_pGameLevel||!Level().Server||old.server_!=Level().Server||old.instance_.expired())return false;
        // Never dereference a cached actor or old server pointer.
        const auto now=observe(*Level().Server,old.id_);
        return now&&old.authority_==now->authority_&&old.story_==now->story_&&
            !old.instance_.owner_before(now->instance_)&&!now->instance_.owner_before(old.instance_);
    }
};
}
