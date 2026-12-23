// Included exactly once in pinned alife_object_registry.cpp (xrGame).
#include "registry_origin_hooks.hpp"
#include "registry_origin_import.hpp"
#include "registry_origin_lifecycle.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "GameObject.h"
#include "Level.h"
#include <atomic>
#include <mutex>
#include <cstdlib>

namespace oxrmp::origin {
namespace detail {
enum class Phase { none, writer, import };
struct Book {
    std::mutex mutex;
    std::uint64_t issued{},serial{};
    Phase phase=Phase::none;const void* owner{};
    registry_origin::Trace scan;registry_origin::Lease live;
    registry_origin::Scope partial{},current{};
    party_disk::Pinned expected;bool observed_reader=false;
    void reset(){serial=0;phase=Phase::none;owner=nullptr;scan.reset();live.clear();partial={};current={};expected.reset();observed_reader=false;}
};
inline Book& book(){static Book b;return b;}
inline thread_local std::uint64_t local_serial=0;
inline std::atomic<bool> watching{false};
inline bool opt_in()noexcept{const char* v=std::getenv("OXRMP_LOCAL_DROPIN");return v&&v[0]=='1'&&v[1]=='\0';}
inline std::uint64_t open(Phase phase,registry_origin::Scope scope={},party_disk::Pinned expected={}){
    auto& b=book();std::lock_guard<std::mutex> l(b.mutex);
    const bool nested=local_serial||b.phase!=Phase::none;
    b.reset();watching.store(false);if(nested||b.issued==UINT64_MAX)return 0;
    b.serial=++b.issued;local_serial=b.serial;b.phase=phase;b.partial=scope;b.expected=std::move(expected);watching.store(true);return b.serial;
}
inline void close(std::uint64_t serial)noexcept{
    if(!serial)return;
    auto& b=book();std::lock_guard<std::mutex> l(b.mutex);
    if(local_serial==serial)local_serial=0;
    if(b.serial!=serial)return;
    b.serial=0;b.phase=Phase::none;
    // Keep an EXACT verified pending export or installed lease only.
    if(!b.partial.base.receipt&&!b.current.valid()){b.reset();watching.store(false);}
    else if(!b.current.valid()&&b.expected){b.reset();watching.store(false);} // unsuccessful guest load
    b.expected.reset();
}
inline bool pass(const Book& b,Phase p){return b.phase==p&&b.serial&&local_serial==b.serial&&(p!=Phase::import||b.observed_reader);}
inline bool compatible(const Profile& p,const registry_origin::Scope& s){
    if(!s.valid()||!bootstrap::valid_base(p,s.base))return false;
    const auto label=p.manifest.substr(p.manifest.rfind(':')+1);
    return p.manifest==party_profile::manifest(s.world,label);
}
inline std::optional<registry_origin::Row> describe(CSE_ALifeDynamicObject* o,std::uint32_t i){
    if(!o||o->ID==UINT16_MAX||o->ID_Parent!=UINT16_MAX||o->m_story_id!=UINT32_MAX)return {};
    AgentKind kind;
    if(smart_cast<CSE_ALifeHumanStalker*>(o))kind=AgentKind::stalker;
    else if(smart_cast<CSE_ALifeMonsterBase*>(o))kind=AgentKind::mutant;
    else return {};
    return registry_origin::Row{i,o->ID,o->m_tSpawnID,kind,o->m_tClassID,o->s_name.c_str()?o->s_name.c_str():""};
}
inline void start(const CALifeObjectRegistry* registry,Phase phase) noexcept{
    if(!local_serial)return;
    auto& b=book();std::lock_guard<std::mutex> l(b.mutex);if(!pass(b,phase))return;
    if(b.owner){b.reset();watching.store(false);return;} // duplicate traversal cannot be paired
    b.owner=registry;b.scan.begin();
}
inline void row(const CALifeObjectRegistry* registry,CSE_ALifeDynamicObject* o,std::uint32_t i,Phase p)noexcept{
    if(!local_serial)return;
    auto& b=book();std::lock_guard<std::mutex> l(b.mutex);
    if(!pass(b,p)||registry!=b.owner)return;
    try{if(!o||!b.scan.row(i,o->ID,describe(o,i)))b.scan.reset();}catch(...){b.scan.reset();}
}
inline void finish(const CALifeObjectRegistry* registry,std::uint32_t n,Phase p)noexcept{
    if(!local_serial)return;
    auto& b=book();std::lock_guard<std::mutex> l(b.mutex);if(pass(b,p)&&b.owner==registry)b.scan.seal(n);
}
}
WriterPass::WriterPass(bool captured) noexcept {
    if(captured&&detail::opt_in())try{serial_=detail::open(detail::Phase::writer);}catch(...){invalidate();}
}
WriterPass::~WriterPass(){detail::close(serial_);}
bool writer_verified(const party_profile::World& world,std::uint64_t epoch,std::uint64_t level,std::uint32_t generation,
                     std::uint64_t receipt,std::uint64_t byte_count,std::uint32_t count) noexcept {
    if(!detail::local_serial)return false;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
    if(!detail::pass(b,detail::Phase::writer)||!b.scan.sealed()||b.scan.count()!=count||!world.valid()||
       !epoch||!level||!generation||!receipt||!checkpoint_size::valid_image(byte_count))return false;
    b.partial={world,{},bootstrap::BaselineId{epoch,level,receipt,byte_count,generation}};return true;
}
bool capture_verified(const Profile& profile,const party_profile::World& world,const party_profile::Guid& campaign,
                      const bootstrap::BaselineId& base) noexcept {
    if(!detail::watching.load())return false;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
    try{
        const registry_origin::Scope scope{world,campaign,base};
        if(!detail::compatible(profile,scope)||!b.owner||b.expected||!b.scan.sealed()||!(b.partial.world==world)||!(b.partial.base==base))return false;
        if(!b.live.install(scope,b.scan))return false;
        b.current=scope;b.partial={};b.scan.reset();return true;
    }catch(...){b.reset();detail::watching.store(false);return false;}
}
ImportObservation::ImportObservation(const std::filesystem::path& saves,const dropin_local::Staged& staged) noexcept {
    if(!detail::opt_in())return;
    try{
        const auto& m=staged.manifest;
        if(dropin_local::matches(saves,staged))
            serial_=detail::open(detail::Phase::import,{m.world,m.campaign,m.base},staged.image);
    }catch(...){invalidate();}
}
ImportObservation::~ImportObservation(){detail::close(serial_);}
void load_input(const void* bytes,std::size_t n) noexcept {
    if(!detail::watching.load())return;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
    if(b.phase!=detail::Phase::import||b.serial!=detail::local_serial||!b.expected||!bytes||
       b.expected->bytes.size()!=n||b.owner||b.observed_reader||std::memcmp(b.expected->bytes.data(),bytes,n)!=0){
        b.reset();detail::watching.store(false);return;
    }
    b.observed_reader=true;
}
void stock_load_completed() noexcept {
    if(!detail::local_serial)return;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
    try{
        if(!detail::pass(b,detail::Phase::import)||!b.owner||!b.scan.sealed()||!b.expected)return;
        if(b.live.install(b.partial,b.scan)){b.current=b.partial;b.partial={};b.scan.reset();}
    }catch(...){b.reset();detail::watching.store(false);}
}
void registry_gone(const void* registry) noexcept {
    if(!detail::watching.load())return;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
    if(b.owner==registry){b.reset();detail::watching.store(false);}
}
void removed(const void* registry,std::uint16_t local_id) noexcept {
    if(!detail::watching.load())return;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
    if(registry==b.owner){b.scan.remove(local_id);b.live.remove(local_id);}
}
void scene_gone(std::uint16_t local_id) noexcept {
    if(!detail::watching.load())return;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
    b.scan.remove(local_id);b.live.remove(local_id);
}
void native_load_fence() noexcept {
    if(!detail::watching.load())return;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
    if(detail::pass(b,detail::Phase::import)&&b.expected&&!b.owner)return;
    b.reset();detail::watching.store(false);
}
void invalidate() noexcept {
    if(!detail::watching.load())return;
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);b.reset();detail::watching.store(false);
}
std::optional<registry_origin::Scope> current_scope() noexcept {
    if(!detail::watching.load())return {};
    auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);if(!b.current.valid())return {};
    return b.current;
}
std::optional<Inspection> inspect(const registry_origin::Scope& expected,CGameObject& obj) noexcept {
    if(!detail::watching.load()||!g_pGameLevel||obj.getDestroy()||!obj.getReady()||
       obj.story_id()!=UINT32_MAX||Level().Objects.net_Find(obj.ID())!=&obj)return {};
    try{
        AgentKind kind;
        if(obj.cast_stalker())kind=AgentKind::stalker;
        else if(obj.cast_base_monster())kind=AgentKind::mutant;
        else return {};
        // No main-thread traversal of the potentially parallel ALife registry.
        // The serialized registry lifetime is fenced by its own remove/reset and
        // remove-online hooks; the owner thread resolves only its CURRENT scene.
        auto& b=detail::book();std::lock_guard<std::mutex> l(b.mutex);
        if(!b.owner||!(b.current==expected))return {};
        if(auto match=b.live.scene(expected,obj.ID(),kind,obj.GetClassId(),obj.cNameSect().c_str()))
            return Inspection{std::move(*match),!!obj.Local()};
    }catch(...){}
    return {};
}
}
