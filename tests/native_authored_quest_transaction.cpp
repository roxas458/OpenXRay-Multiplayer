// Integration fixture: real pinned CGameTaskRegistry and detached stock CSE
// consumables. No running Level, Actor(), retail task script, or live owner.
#include "StdAfx.h"
#include "GameTask.h"
#include "stock_quest_witness.hpp"
#include "resident_medkit.hpp"
#include "authored_quest_transaction.hpp"
#include <cstdio>
#include <stdexcept>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
using namespace oxrmp;
namespace ri=resident_inventory;
namespace sq=stock_quest;
namespace {
using Book=ri::NativeSuppliesBook;
using K=personal::Kind;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"authored transaction line %d: %s\n",__LINE__,#x);return 1;}}while(false)
constexpr auto task_id="oxrmp_authored_medkit_exchange";
bool phase(ETaskState s,QuestPhase& out){
    if(s==eTaskStateInProgress)out=QuestPhase::active;
    else if(s==eTaskStateCompleted)out=QuestPhase::completed;
    else if(s==eTaskStateFail)out=QuestPhase::failed;
    else return false;
    return true;
}
void fixture_init(CGameTask& task,const char* id,unsigned received,ETaskState state){
    task.m_ID=id;task.m_Title="Supplies for the guide";task.m_ReceiveTime=received;
    task.m_icon_rect.set(0,0,1,1);
    CMemoryWriter w;task.SGameTaskObjective::save(w);w.seek(0);w.w_u32(state);
    IReader r(w.pointer(),static_cast<int>(w.size()));task.SGameTaskObjective::load(r);
}
// Deliberate test-only, typed access to the PROTECTED enum in the genuine
// stock object. No memory offsets, no spoofed Actor(), no live task manager.
// This models a future engine-owned callback-free commit primitive. The real
// stock SetTaskState dispatches global Actor/Lua/Level callbacks, so it CANNOT
// be a provider of this noexcept contract. Never link this into xrGame.
struct FixtureState : SGameTaskObjective {
    static constexpr ETaskState SGameTaskObjective::* field() noexcept{return &FixtureState::m_task_state;}
};
struct Stage {
    CGameTask* exact;
    bool current(const void* root)const noexcept{return exact==root&&exact->GetTaskState()==eTaskStateInProgress;}
    void finish()noexcept{exact->*FixtureState::field()=eTaskStateCompleted;}
};
int run(){
    const party_profile::World world{{11,12},{13,14}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"authored-quest-fixture"),wire_version};
    const personal::Guid campaign{15,16};auto fox=personal::bind_guest(profile,campaign,{21,22}),raven=personal::bind_guest(profile,campaign,{23,24});CHECK(fox&&raven);
    const ri::Scope scope{profile,campaign,99,3};int story_actor=0;
    CGameTaskRegistry registry;
    const sq::Context story{world,81,campaign_level_id(profile.adapter),scope.world,&story_actor,&registry};
    auto scan=[&](){return sq::capture_registry(story,registry,[](const vGameTasks& rows)->std::optional<JournalBook>{
        return journal_capture::capture(rows,[](const SGameTaskKey& r){return r.game_task;},
            [](const shared_str& v,std::size_t){return v.size()?std::string(v.c_str()):std::string();},phase,[](CGameTask*){return false;});
    });};
    auto* private_task=xr_new<CGameTask>();fixture_init(*private_task,task_id,100,eTaskStateCompleted);
    vGameTasks private_rows;private_rows.emplace_back(private_task->m_ID);private_rows.back().game_task=private_task;registry.add(42,private_rows);
    const auto empty=scan();CHECK(empty&&empty->book.rows.empty());
    const sq::Caller fox_take{2,{17,story.generation,story.level,9,10,12}};
    // Existing native registry fixture creates actual host-owned canonical row.
    auto* task=xr_new<CGameTask>();fixture_init(*task,task_id,101,eTaskStateInProgress);
    vGameTasks rows;rows.emplace_back(task->m_ID);rows.back().game_task=task;registry.add(0,rows);
    auto active=scan();sq::Pass take(empty,fox_take);auto accepted=take.finish(active,fox_take);CHECK(accepted&&accepted->card.change==TaskChange::accepted);
    JournalStore publication;CHECK(publication.observe(active->book,story.generation));
    lifetime::Owner fox_link,raven_link;
    resident::Link fl{2,fox_link.mark()},rl{3,raven_link.mark()};
    bool open=true,allowed=true,contact=true;unsigned checks=0,fail_at=0;
    auto guard=[&](const ri::Scope& s){return open&&s.session==scope.session&&s.world==scope.world;};
    auto change=[&](const ri::Scope& s){return guard(s)&&allowed;};
    auto pos=[&](const auto& l)->std::optional<ri::Point>{return l.socket.alive()?std::optional<ri::Point>{{1,2,3}}:std::nullopt;};
    auto reach=[](const auto&,const auto&){return true;};
    Book book(scope,guard,change,pos,reach,ri::Origin::new_members);
    personal::State kit;kit.items.push_back({1,K::medkit,1,1000,0});
    personal::State multiple=kit;multiple.items[0].count=2;
    auto f=book.enroll({fl,*fox,{1,multiple}}),r=book.enroll({rl,*raven,{1,kit}});CHECK(f&&r);
    auto f_pay=book.inspect(*f,K::medkit).front(),r_pay=book.inspect(*r,K::medkit).front();
    const auto before=book.snapshot();CHECK(before&&before->members().size()==2);
    CSE_ALifeItem unrelated("medkit");unrelated.init();unrelated.ID=77;unrelated.ID_Parent=0;
    Stage staged{task};
    const sq::Caller raven_turn_in{3,{41,story.generation,story.level,9,10,15}};
    ri::QuestPayment payment{accepted->key,0,publication.book()->revision,raven_turn_in.choice.sequence};
    auto witness=[&](const ri::Scope& s,const resident::Link& l,const personal::Binding& b,const ri::QuestPayment&){
        ++checks;return guard(s)&&contact&&checks!=fail_at&&l.id==rl.id&&l.socket.same(rl.socket)&&ri::same(b,*raven);
    };
    namespace aq=authored_quest::research;
    auto prep=[&](const sq::Caller& caller= sq::Caller{}){
        return aq::TurnIn::prepare(*active,publication.book(),scope,caller.peer?caller:raven_turn_in,{rl,*raven},payment);
    };
    auto submit=[&](aq::TurnIn& plan,const Book::Member& member,const Book::Carry& carried,Stage& stage){
        return plan.commit_fixture(book,member,carried,scan,[&]{return publication.book();},witness,stage);
    };
    CHECK(!authored_quest::retail_provider_available());
    auto foreign=payment;foreign.key.received=100; // same task ID in private owner #42
    CHECK(!aq::TurnIn::prepare(*active,publication.book(),scope,raven_turn_in,{rl,*raven},foreign));
    auto old_revision=payment;++old_revision.revision;
    CHECK(!aq::TurnIn::prepare(*active,publication.book(),scope,raven_turn_in,{rl,*raven},old_revision));
    auto wrong_scope=scope;++wrong_scope.session;
    auto foreign_book=aq::TurnIn::prepare(*active,publication.book(),wrong_scope,raven_turn_in,{rl,*raven},payment);
    CHECK(foreign_book&&!submit(*foreign_book,*r,r_pay,staged));
    auto wrong_socket=aq::TurnIn::prepare(*active,publication.book(),scope,raven_turn_in,{resident::Link{3,fox_link.mark()},*raven},payment);
    CHECK(wrong_socket&&!submit(*wrong_socket,*r,r_pay,staged));
    auto wrong=prep();CHECK(wrong&&!submit(*wrong,*f,f_pay,staged)); // exact wrong payer
    CHECK(book.current(*before)&&task->GetTaskState()==eTaskStateInProgress);
    auto revoked=prep();contact=false;CHECK(revoked&&!submit(*revoked,*r,r_pay,staged));contact=true;
    CHECK(!submit(*revoked,*r,r_pay,staged)&&book.current(*before)); // one-use attempt
    auto expired=prep();fail_at=checks+2; // contact lost while reward is being staged
    CHECK(expired&&!submit(*expired,*r,r_pay,staged)&&checks==fail_at&&book.current(*before));fail_at=0;
    auto throwing=prep();CHECK(throwing&&!throwing->commit_fixture(book,*r,r_pay,scan,[&]{return publication.book();},
        [](const ri::Scope&,const resident::Link&,const personal::Binding&,const ri::QuestPayment&)->bool{
            throw std::runtime_error("fixture preflight rejected");
        },staged)&&book.current(*before)&&task->GetTaskState()==eTaskStateInProgress);
    auto stale=prep();CHECK(stale);Stage other{private_task};CHECK(!submit(*stale,*r,r_pay,other)&&book.current(*before));
    auto plan=prep();CHECK(plan);auto receipt=submit(*plan,*r,r_pay,staged);

    CHECK(receipt&&receipt->player()==raven->player()&&receipt->consumed()==r_pay.instance()&&
        receipt->reward().kind()==K::antirad&&receipt->reward().instance()!=r_pay.instance());
    // RED before this boundary: custody alone succeeds but canonical actual
    // registry remains active. All peers must count this one native quest.
    const auto done=scan();sq::Pass turn(active,raven_turn_in);auto completed=turn.finish(done,raven_turn_in);
    CHECK(completed&&completed->key==accepted->key&&completed->card.change==TaskChange::completed);
    const auto old_edition=publication.book();CHECK(publication.observe(completed->journal,story.generation));
    // Actual host journal, not a second authored quest model. An existing and
    // a late receiver see exactly the same completed root.
    auto copy=[&](JournalReceiver& peer,const JournalPtr& base,const JournalPtr& next){
        const auto h=journal_plan(story.level,base,next);
        if(!peer.begin(story.level,h,story.generation))return false;
        for(unsigned i=h.prefix;i<unsigned(h.count-h.suffix);++i)
            if(!peer.append(story.level,{story.level,h.revision,static_cast<std::uint16_t>(i),next->rows[i],story.generation},story.generation))return false;
        return peer.complete_book()&&peer.complete_book()->rows==next->rows;
    };
    JournalReceiver early,late;CHECK(copy(early,{},old_edition));
    CHECK(copy(early,old_edition,publication.book())&&copy(late,{},publication.book()));
    CHECK(book.inspect(*f,K::medkit).size()==2&&book.inspect(*f,K::antirad).empty());
    CHECK(book.inspect(*r,K::medkit).empty()&&book.inspect(*r,K::antirad).size()==1);
    CHECK(private_task->GetTaskState()==eTaskStateCompleted&&registry.object(42,true)->front().game_task==private_task);
    CHECK(unrelated.ID==77&&unrelated.ID_Parent==0&&unrelated.can_save()&&!g_actor&&!g_pGameLevel&&!g_ai_space);
    CHECK(!submit(*plan,*r,r_pay,staged)); // at most one payment
    auto again=payment;again.revision=publication.book()->revision;again.sequence++;
    auto fresh_caller=raven_turn_in;++fresh_caller.choice.sequence;
    CHECK(!aq::TurnIn::prepare(*done,publication.book(),scope,fresh_caller,{rl,*raven},again));
    // Real stock task-level round-trip, not a retail ALife level/save load.
    // A fresh epoch, registry/root pointer and request cannot repay a completed
    // canonical task restored from the native serialized bytes.
    CMemoryWriter saved;task->save(saved);IReader read(saved.pointer(),static_cast<int>(saved.size()));
    CGameTaskRegistry loaded_registry;auto* loaded=xr_new<CGameTask>();loaded->load(read);
    vGameTasks loaded_rows;loaded_rows.emplace_back(loaded->m_ID);loaded_rows.back().game_task=loaded;loaded_registry.add(0,loaded_rows);
    auto restored_scope=scope;restored_scope.world=5;
    auto restored_context=story;restored_context.generation=restored_scope.world;restored_context.registry=&loaded_registry;
    auto restored=sq::capture_registry(restored_context,loaded_registry,[](const vGameTasks& values)->std::optional<JournalBook>{
        return journal_capture::capture(values,[](const SGameTaskKey& row){return row.game_task;},
            [](const shared_str& v,std::size_t){return v.size()?std::string(v.c_str()):std::string();},phase,[](CGameTask*){return false;});
    });
    JournalStore reloaded_book;CHECK(restored&&restored->book.rows==done->book.rows&&reloaded_book.observe(restored->book,restored_context.generation));
    fresh_caller.choice.generation=restored_context.generation;again.revision=reloaded_book.book()->revision;
    CHECK(!aq::TurnIn::prepare(*restored,reloaded_book.book(),restored_scope,fresh_caller,{rl,*raven},again));
    CHECK(checks>=2);
    return 0;
}
std::string config(){
    std::string ini="[ordinary]\ninv_weight=0.3\ncost=150\nmax_uses=1\nremove_after_use=true\ncan_take=true\ncan_trade=true\n";
    for(const auto& r:ri::supply_recipes){ini+='[';ini+=r.section;ini+="]:ordinary\nclass=";
        if(r.cls==CLSID_IITEM_MEDKIT)ini+="II_MEDKI";else if(r.cls==CLSID_IITEM_BANDAGE)ini+="II_BANDG";
        else if(r.cls==CLSID_IITEM_ANTIRAD)ini+="II_ANTIR";else ini+="II_FOOD";
        ini+='\n';}
    ini+="[script]\ncurrent_server_entity_version=1\n";return ini;
}
}
int main(){
    Memory._initialize();static char args[]="";Core.Params=args;GEnv.isDedicatedServer=true;
    int rc=0;{
        auto ini=config();IReader reader(ini.data(),ini.size());CInifile settings(&reader);pSettings=&settings;
        g_object_factory=xr_new<CObjectFactory>();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        rc=run();
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }Memory._destroy();
    if(!rc)std::puts("AUTHORED_QUEST_FIXTURE_OK canonical native task + exact private medkit/antirad commitment; retail provider disabled");
    return rc;
}
