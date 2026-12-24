// Actual pinned stock factory and CSE_ALifeItem constructors, synthetic local
// INI. No stock client object, game server, Lua, ALife registry or retail save.
#include "StdAfx.h"
#include "resident_medkit.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <cstdio>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
using namespace oxrmp;
namespace ri=resident_inventory;
namespace {
using K=personal::Kind;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"resident supplies line %d: %s\n",__LINE__,#x);return 1;}}while(false)
unsigned count(const personal::State& s,K kind){unsigned n=0;for(auto& i:s.items)if(i.kind==kind)n+=i.count;return n;}
std::vector<personal::Item> unmaterialized(const personal::State& s){std::vector<personal::Item> out;for(const auto& row:s.items)if(!ri::recipe(row.kind))out.push_back(row);return out;}
bool same_non_supplies(const personal::State& a,const personal::State& b){
    return a.health==b.health&&a.hand==b.hand&&a.outfit==b.outfit&&a.detector==b.detector&&unmaterialized(a)==unmaterialized(b);
}
bool same_key(const personal::Binding& a,const personal::Binding& b){return ri::same(a,b);}
std::string config(const char* override_section=nullptr,const char* extra=nullptr){
    std::string ini="[ordinary]\ninv_weight=0.3\ncost=150\nmax_uses=1\nremove_after_use=true\ncan_take=true\ncan_trade=true\n";
    for(const auto& r:ri::supply_recipes){
        ini+='[';ini+=r.section;ini+="]:ordinary\nclass=";
        if(r.cls==CLSID_IITEM_MEDKIT)ini+="II_MEDKI";else if(r.cls==CLSID_IITEM_BANDAGE)ini+="II_BANDG";
        else if(r.cls==CLSID_IITEM_ANTIRAD)ini+="II_ANTIR";else ini+="II_FOOD";
        ini+='\n';if(override_section&&extra&&!std::strcmp(r.section,override_section)){ini+=extra;ini+='\n';}
    }
    ini+="[script]\ncurrent_server_entity_version=1\n";return ini;
}
int factory(){
    // Prove the exact real registered stock server type for each allowed local
    // section before trusting the private direct constructor.
    for(const auto& recipe:ri::supply_recipes){
        auto* raw=F_entity_Create(recipe.section,true);CHECK(raw);
        auto* actual=dynamic_cast<CSE_ALifeItem*>(raw);
        const bool ok=actual&&typeid(*actual)==typeid(CSE_ALifeItem)&&actual->m_tClassID==recipe.cls&&actual->s_name.c_str()&&
            !std::strcmp(actual->s_name.c_str(),recipe.section)&&actual->m_self==actual&&actual->ID==UINT16_MAX&&actual->ID_Parent==UINT16_MAX&&actual->can_save();
        F_entity_Destroy(raw);CHECK(ok);
        auto item=ri::NativeSupply::create(recipe.kind);CHECK(item&&item->detached()&&item->kind()==recipe.kind);
    }
    CHECK(!ri::NativeSupply::create(K::ammo9x18)&&!ri::NativeSupply::create(K::pm)&&!ri::NativeSupply::create(K::jacket)&&!ri::NativeSupply::create(K::echo));
    CHECK(!ri::NativeSupply::create(static_cast<K>(255))&&!ri::NativeSupply::living());
    return 0;
}
int custody(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"native-supplies"),wire_version};
    personal::Guid campaign{5,6};auto a=personal::bind_guest(profile,campaign,{10,11}),b=personal::bind_guest(profile,campaign,{12,13});CHECK(a&&b);
    auto source=personal::starter(),dest=personal::starter();
    source.items.push_back({6,K::antirad,1,1000,0});source.items.push_back({7,K::sausage,2,1000,0});source.items.push_back({8,K::tin,1,1000,0});
    source.items.push_back({9,K::bandage,1,1000,0}); // separate persisted stack, exact row debit expected
    dest.items.erase(std::find_if(dest.items.begin(),dest.items.end(),[](auto& i){return i.kind==K::medkit;}));
    CHECK(personal::valid(source)&&personal::valid(dest));
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("oxrmp-native-supplies-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{dir};
    personal::Store store(dir);
    CHECK(store.join(*a,personal::Arrival::first).status==personal::Status::created&&store.join(*b,personal::Arrival::first).status==personal::Status::created);
    CHECK(store.update(*a,1,source).status==personal::Status::updated&&store.update(*b,1,dest).status==personal::Status::updated);
    const personal::CheckpointKey first{campaign_level_id(profile.adapter),111,500},second{first.level,222,500};
    CHECK(store.seal_checkpoint(profile,campaign,first,{{*a,2,source},{*b,2,dest}}).status==personal::Status::created);
    lifetime::Owner one,two;std::uint64_t session=9;std::uint32_t world=1;bool allowed=false,reachable=true;
    const auto guard=[&](const ri::Scope& s){return s.session==session&&s.world==world;};
    auto change=[&](const ri::Scope& s){return guard(s)&&allowed;};
    ri::Point ax{1,0,0},bx{3,0,0};
    auto pose=[&](const resident::Link& l)->std::optional<ri::Point>{
        if(l.id==2&&l.socket.same(one.mark()))return ax;
        if(l.id==3&&l.socket.same(two.mark()))return bx;
        return {};
    };
    auto reach=[&](const ri::Point&,const ri::Point&){return reachable;};
    auto pairing=[&](const ri::Scope& s,const resident::Link& l,const personal::Binding& key){return guard(s)&&((l.id==2&&l.socket.same(one.mark())&&same_key(key,*a))||
        (l.id==3&&l.socket.same(two.mark())&&same_key(key,*b)));};
    const auto verified=[&](const ri::Scope& s,personal::CheckpointKey key){return guard(s)&&ri::same_checkpoint(key,world==1?first:second);};
    using Book=ri::NativeSuppliesBook;
    std::optional<Book::Member> stale_member;std::optional<Book::Carry> stale_carry;std::optional<Book::Ground> stale_ground;
    personal::State saved_a,saved_b;
    unsigned total=0;for(auto kind:ri::supplies)total+=count(source,kind)+count(dest,kind);
    // A real unrelated stock medkit stays in its original native inventory.
    CSE_ALifeItem untouched("medkit");untouched.init();untouched.ID=77;untouched.ID_Parent=88;
    {
        Book book({profile,campaign,session,world},guard,change,pose,reach,ri::Origin::returning_checkpoint);
        CHECK(book.restore_checkpoint(store,first,{*b,*a},verified)&&ri::NativeSupply::living()==total);allowed=true;
        const resident::Link alice{2,one.mark()},bob{3,two.mark()};
        auto aa=book.enroll_restored(alice,*a,pairing),bb=book.enroll_restored(bob,*b,pairing);CHECK(aa&&bb);
        // Cannot use another catalog to instantiate the same persistent member.
        ri::NativeBook legacy({profile,campaign,session,world},guard,change,pose,reach,ri::Origin::new_members);
        CHECK(!legacy.enroll({alice,*a,{2,source}}));
        const auto counts=book.counts(*aa);CHECK(counts);
        for(std::size_t n=0;n<ri::supplies.size();++n)CHECK((*counts)[n]&&*(*counts)[n]==count(source,ri::supplies[n]));
        CHECK(!book.count(*aa,K::ammo9x18)&&book.inspect(*aa,K::pm).empty());
        // Move second stack's third bandage, not an arbitrary matching type.
        const auto bandages=book.inspect(*aa,K::bandage);CHECK(bandages.size()==3&&bandages.back().kind()==K::bandage);
        auto transferred=book.transfer(*aa,bandages.back(),*bb);CHECK(transferred&&transferred->kind()==K::bandage&&transferred->instance()==bandages.back().instance());
        CHECK(!book.transfer(*aa,bandages.back(),*bb));
        auto snapshot=book.snapshot();CHECK(snapshot&&snapshot->members().size()==2);
        const auto& left=snapshot->members()[0].state;
        CHECK(std::none_of(left.items.begin(),left.items.end(),[](const auto& i){return i.id==9;}));
        CHECK(std::find_if(left.items.begin(),left.items.end(),[](const auto& i){return i.id==4&&i.kind==K::bandage&&i.count==2;})!=left.items.end());
        // Every other type uses the same native object throughout drop/pickup;
        // a different type's view must never expose or alias its custody ticket.
        for(const auto kind:ri::supplies){
            if(kind==K::bandage)continue;
            const auto carry=book.inspect(*aa,kind);CHECK(!carry.empty()&&carry.front().kind()==kind);
            auto ground=book.drop(*aa,carry.front());CHECK(ground&&ground->kind()==kind&&ground->instance()==carry.front().instance()&&!book.snapshot());
            CHECK(book.visible(*bb,kind).size()==1);
            const auto wrong_kind=kind==K::medkit?K::bread:K::medkit;CHECK(book.visible(*bb,wrong_kind).empty());
            bx={3.001f,0,0};CHECK(!book.pickup(*bb,*ground));bx={3,0,0};reachable=false;CHECK(!book.pickup(*bb,*ground));reachable=true;
            auto held=book.pickup(*bb,*ground);CHECK(held&&held->kind()==kind&&held->instance()==carry.front().instance()&&!book.pickup(*aa,*ground));
            CHECK(!book.drop(*aa,carry.front()));
            stale_member=bb;stale_carry=held;stale_ground=ground;
        }
        auto exact=book.snapshot();CHECK(exact&&exact->members().size()==2&&ri::NativeSupply::living()==total);
        saved_a=exact->members()[0].state;saved_b=exact->members()[1].state;
        for(const auto kind:ri::supplies)CHECK(count(saved_a,kind)+count(saved_b,kind)==count(source,kind)+count(dest,kind));
        CHECK(same_non_supplies(saved_a,source)&&same_non_supplies(saved_b,dest));
        allowed=false;auto members=book.checkpoint_members<personal::CheckpointMember>(*exact);CHECK(members);
        CHECK(store.seal_checkpoint(profile,campaign,second,*members).status==personal::Status::created);
    }
    CHECK(!ri::NativeSupply::living());
    one.retire();two.retire();one=lifetime::Owner{};two=lifetime::Owner{};session=10;world=3;
    // A locally protected inherited section prevents staging the WHOLE group;
    // there is no substitution, partial materialization or dropping rows.
    {
        auto original=pSettings;auto altered=config("bread","script_binding=protected_local");IReader r(altered.data(),altered.size());CInifile bad(&r);pSettings=&bad;
        Book rejected({profile,campaign,session,world},guard,change,pose,reach,ri::Origin::returning_checkpoint);
        const bool refused=!rejected.restore_checkpoint(store,second,{*a,*b},verified)&&!rejected.snapshot()&&!ri::NativeSupply::living();
        pSettings=original;CHECK(refused);
    }
    const auto births=ri::NativeSupply::creations();
    {
        Book restored({profile,campaign,session,world},guard,change,pose,reach,ri::Origin::returning_checkpoint);
        CHECK(restored.restore_checkpoint(store,second,{*a,*b},verified)&&ri::NativeSupply::living()==total&&ri::NativeSupply::creations()==births+total);
        auto snapshot=restored.snapshot();CHECK(snapshot&&snapshot->members()[0].state==saved_a&&snapshot->members()[1].state==saved_b);
        allowed=true;const resident::Link alice{2,one.mark()},bob{3,two.mark()};
        auto aa=restored.enroll_restored(alice,*a,pairing),bb=restored.enroll_restored(bob,*b,pairing);CHECK(aa&&bb&&stale_member&&stale_carry&&stale_ground);
        CHECK(!restored.drop(*stale_member,*stale_carry)&&!restored.drop(*bb,*stale_carry)&&!restored.pickup(*aa,*stale_ground));
        for(const auto kind:ri::supplies){auto ac=restored.count(*aa,kind),bc=restored.count(*bb,kind);CHECK(ac&&bc&&*ac==count(saved_a,kind)&&*bc==count(saved_b,kind));}
        CHECK(untouched.ID==77&&untouched.ID_Parent==88&&untouched.m_fCondition==1.f&&untouched.can_save());
    }
    CHECK(!ri::NativeSupply::living()&&!g_actor&&!g_pGameLevel&&!g_ai_space);
    return 0;
}
int quest_custody(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"native-quest-custody"),wire_version};
    const personal::Guid campaign{51,61};auto a=personal::bind_guest(profile,campaign,{70,71}),b=personal::bind_guest(profile,campaign,{80,81});CHECK(a&&b);
    auto source=personal::starter(),dest=personal::starter();
    source.items.push_back({6,K::medkit,1,1000,0}); // exact second physical unit/row, not first matching row
    source.items.push_back({7,K::antirad,1,1000,0});
    const auto total=count(source,K::medkit)+count(source,K::bandage)+count(source,K::bread)+count(source,K::antirad)+
        count(dest,K::medkit)+count(dest,K::bandage)+count(dest,K::bread);
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("oxrmp-native-quest-custody-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{dir};
    personal::Store store(dir);
    CHECK(store.join(*a,personal::Arrival::first).status==personal::Status::created&&store.join(*b,personal::Arrival::first).status==personal::Status::created);
    CHECK(store.update(*a,1,source).status==personal::Status::updated&&store.update(*b,1,dest).status==personal::Status::updated);
    const personal::CheckpointKey before{campaign_level_id(profile.adapter),555,800},after{before.level,666,810};
    CHECK(store.seal_checkpoint(profile,campaign,before,{{*a,2,source},{*b,2,dest}}).status==personal::Status::created);
    bool allowed=false,completed=false;unsigned world=1;std::uint64_t session=61;
    lifetime::Owner one,two;const auto guard=[&](const ri::Scope& scope){return scope.world==world&&scope.session==session;};
    auto change=[&](const ri::Scope& scope){return guard(scope)&&allowed;};
    const auto pose=[](const resident::Link&)->std::optional<ri::Point>{return ri::Point{1,1,1};};
    const auto reach=[](const ri::Point&,const ri::Point&){return true;};
    const auto pairing=[&](const ri::Scope& scope,const resident::Link& l,const personal::Binding& key){return guard(scope)&&
        ((l.id==2&&l.socket.same(one.mark())&&ri::same(key,*a))||(l.id==3&&l.socket.same(two.mark())&&ri::same(key,*b)));};
    const auto loaded=[&](const ri::Scope& scope,personal::CheckpointKey key){return guard(scope)&&ri::same_checkpoint(key,world==1?before:after);};
    const ri::QuestPayment pay{{97,1,1},0,3,9};
    auto witness=[&](const ri::Scope& scope,const resident::Link& link,const personal::Binding& key,const ri::QuestPayment& intent){
        return !completed&&pairing(scope,link,key)&&ri::same(key,*a)&&intent.key==pay.key&&intent.objective==0&&intent.revision==pay.revision&&intent.sequence==pay.sequence;
    };
    using Book=ri::NativeSuppliesBook;
    std::optional<Book::Member> stale_member;std::optional<Book::Carry> stale_payment,stale_reward;
    personal::State earned;
    // Stock story actor and native global registry remain entirely outside this
    // private typed transaction. This unrelated native stock CSE cannot pay.
    CSE_ALifeItem untouched("medkit");untouched.init();untouched.ID=91;untouched.ID_Parent=0;
    {
        Book book({profile,campaign,session,world},guard,change,pose,reach,ri::Origin::returning_checkpoint);
        CHECK(book.restore_checkpoint(store,before,{*a,*b},loaded)&&ri::NativeSupply::living()==total);allowed=true;
        const resident::Link alice{2,one.mark()},bob{3,two.mark()};
        const auto aa=book.enroll_restored(alice,*a,pairing),bb=book.enroll_restored(bob,*b,pairing);CHECK(aa&&bb);
        auto first=book.inspect(*aa,K::medkit),other=book.inspect(*bb,K::medkit);CHECK(first.size()==2&&other.size()==1);
        const auto original=book.snapshot();CHECK(original);
        CHECK(!book.exchange_medkit_for_antirad(*aa,other.front(),pay,witness)); // cannot use other member's native supply
        unsigned calls=0;const auto expire=[&](const ri::Scope& s,const resident::Link& l,const personal::Binding& k,const ri::QuestPayment& i){
            return witness(s,l,k,i)&&++calls==1;
        };
        CHECK(!book.exchange_medkit_for_antirad(*aa,first.back(),pay,expire)&&calls==2&&book.current(*original)&&ri::NativeSupply::living()==total);
        const auto result=book.exchange_medkit_for_antirad(*aa,first.back(),pay,witness);
        CHECK(result&&result->player()==a->player()&&result->consumed()==first.back().instance()&&result->reward().kind()==K::antirad&&
            result->reward().instance()!=first.back().instance()&&ri::NativeSupply::living()==total);
        completed=true; // fixture's independently-authorized prepared authored completion (not stock task manager)
        CHECK(!book.current(*original)&&!book.drop(*aa,first.back())&&book.count(*aa,K::medkit)==1&&book.count(*aa,K::antirad)==2);
        auto always=[](const ri::Scope&,const resident::Link&,const personal::Binding&,const ri::QuestPayment&){return true;};
        CHECK(!book.exchange_medkit_for_antirad(*aa,first.front(),{pay.key,0,4,10},always));
        CHECK(!book.exchange_medkit_for_antirad(*bb,other.front(),pay,always)); // global, not one paid quest per player
        auto snapshot=book.snapshot();CHECK(snapshot&&snapshot->members().size()==2&&snapshot->members()[1].state==dest);
        earned=snapshot->members()[0].state;
        CHECK(same_non_supplies(source,earned)&&count(earned,K::antirad)==2&&count(earned,K::medkit)==1);
        CHECK(std::none_of(earned.items.begin(),earned.items.end(),[](auto& i){return i.id==6;}));
        stale_member=aa;stale_payment=first.back();stale_reward=result->reward();
        allowed=false;auto members=book.checkpoint_members<personal::CheckpointMember>(*snapshot);CHECK(members);
        CHECK(store.seal_checkpoint(profile,campaign,after,*members).status==personal::Status::created);
    }
    CHECK(!ri::NativeSupply::living());one.retire();two.retire();one=lifetime::Owner{};two=lifetime::Owner{};session=62;world=3;
    {
        // Hydrate the exact independently sealed completed quest's item state;
        // no fresh reward and no retry of old native payment after scope change.
        Book restored({profile,campaign,session,world},guard,change,pose,reach,ri::Origin::returning_checkpoint);
        CHECK(restored.restore_checkpoint(store,after,{*b,*a},loaded)&&ri::NativeSupply::living()==total);allowed=true;
        const auto aa=restored.enroll_restored({2,one.mark()},*a,pairing),bb=restored.enroll_restored({3,two.mark()},*b,pairing);CHECK(aa&&bb);
        const auto exact=restored.snapshot();CHECK(exact&&exact->members()[0].state==earned&&exact->members()[1].state==dest);
        CHECK(stale_member&&stale_payment&&stale_reward&&!restored.exchange_medkit_for_antirad(*stale_member,*stale_payment,pay,witness)&&!restored.drop(*aa,*stale_reward));
        CHECK(!restored.exchange_medkit_for_antirad(*aa,restored.inspect(*aa,K::medkit).front(),pay,witness)); // completed quest restore witness denies a new payment
        CHECK(restored.current(*exact)&&untouched.ID==91&&untouched.ID_Parent==0&&untouched.can_save());
    }
    CHECK(!ri::NativeSupply::living());return 0;
}
int rejects(){
    auto* original=pSettings;
    for(const auto* change:{"quest_item=true","can_trade=false","can_take=false","max_uses=2","remove_after_use=false","condition=0.5","custom_data=blocked.ltx","use2_action_functor=blocked"}){
        auto altered=config("antirad",change);IReader r(altered.data(),altered.size());CInifile bad(&r);pSettings=&bad;
        const bool refused=!ri::NativeSupply::create(K::antirad);pSettings=original;CHECK(refused);
    }
    static char wrong[]="[bandage]\nclass=II_MEDKI\ninv_weight=0.1\ncost=15\n";
    IReader r(wrong,sizeof(wrong)-1);CInifile bad(&r);pSettings=&bad;
    const bool refused=!ri::NativeSupply::create(K::bandage);pSettings=original;CHECK(refused);
    static char inherited[]="[parent]\ninv_weight=0.3\ncost=150\nscript_binding=protected_local\n[conserva]:parent\nclass=II_FOOD\n";
    IReader r2(inherited,sizeof(inherited)-1);CInifile protected_parent(&r2);pSettings=&protected_parent;
    const bool denied=!ri::NativeSupply::create(K::tin);pSettings=original;CHECK(denied);
    return 0;
}
}
int main(){
    static_assert(!std::is_convertible_v<ri::NativeSupply*,CSE_Abstract*>);
    Memory._initialize();static char args[]="";Core.Params=args;GEnv.isDedicatedServer=true;
    int rc=0;{
        auto ini=config();IReader reader(ini.data(),ini.size());CInifile settings(&reader);pSettings=&settings;
        g_object_factory=xr_new<CObjectFactory>();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        rc=factory();if(!rc)rc=custody();if(!rc)rc=quest_custody();if(!rc)rc=rejects();
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }Memory._destroy();
    if(!rc)std::puts("NATIVE_RESIDENT_SUPPLIES_OK six stock sections/four actual factory classes, exact typed row custody, blocked protected config, exact authored native payment/reward and complete checkpoint rehydration");
    return rc;
}
