#include "resident_inventory.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
using namespace oxrmp;
namespace ri=resident_inventory;
namespace {
using K=personal::Kind;
struct Unit{
    static inline unsigned live=0;
    const K kind;ri::Point where{};
    explicit Unit(K k):kind(k){++live;}~Unit(){--live;}
    static bool config(){return true;}bool detached()const{return true;}
    static std::unique_ptr<Unit> create(){return std::make_unique<Unit>(K::medkit);}
    void place(const ri::Point& at)noexcept{where=at;}ri::Point position()const noexcept{return where;}
};
struct Catalog{
    static inline std::optional<K> reject;
    static bool supports(K k){return std::find(ri::supplies.begin(),ri::supplies.end(),k)!=ri::supplies.end();}
    static bool ready(){return true;}
    static std::unique_ptr<Unit> create(K k){return reject==k?nullptr:std::make_unique<Unit>(k);}
    static bool valid(const Unit& unit,K k){return supports(k)&&reject!=k&&unit.kind==k&&unit.detached();}
};
#define CHECK(x) do{if(!(x)){std::cerr<<"resident supplies contract line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
unsigned count(const personal::State& s,K kind){unsigned n=0;for(auto& x:s.items)if(x.kind==kind)n+=x.count;return n;}
}
int main(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"supplies"),wire_version};
    const personal::Guid campaign{5,6};auto a=personal::bind_guest(profile,campaign,{21,22}),b=personal::bind_guest(profile,campaign,{23,24});CHECK(a&&b);
    lifetime::Owner one,two;const resident::Link alice{2,one.mark()},bob{3,two.mark()};
    auto source=personal::starter(),dest=personal::starter();
    source.items.push_back({6,K::bandage,1,1000,0});source.items.push_back({7,K::tin,1,1000,0});
    auto& bandage=dest.items[3];CHECK(bandage.kind==K::bandage);bandage.count=30; // exact whole bag capacity: 1 medkit+30 bandages+1 bread
    CHECK(personal::valid(source)&&personal::valid(dest));
    bool allowed=true;auto gate=[](const ri::Scope&){return true;};auto changes=[&](const ri::Scope&){return allowed;};
    auto pose=[](const resident::Link& l)->std::optional<ri::Point>{return l.id>1?std::optional<ri::Point>{ri::Point{1,1,1}}:std::nullopt;};
    auto reach=[](const ri::Point&,const ri::Point&){return true;};
    using Book=ri::Book<Unit,Catalog>;
    {
        Book book({profile,campaign,10,1},gate,changes,pose,reach,ri::Origin::new_members);
        Catalog::reject=K::tin;CHECK(!book.enroll({alice,*a,{1,source}})&&!Unit::live&&!book.snapshot());
        Catalog::reject.reset();auto aa=book.enroll({alice,*a,{1,source}}),bb=book.enroll({bob,*b,{1,dest}});CHECK(aa&&bb&&Unit::live==38);
        auto second=book.inspect(*aa,K::bandage).back();CHECK(second.kind()==K::bandage);
        auto before=book.snapshot();CHECK(before&&book.current(*before));
        CHECK(!book.transfer(*aa,second,*bb)&&book.current(*before)); // capacity total, not each kind separately
        auto ground=book.drop(*aa,second);CHECK(ground&&ground->kind()==K::bandage&&!book.snapshot());
        CHECK(!book.pickup(*bb,*ground)&&book.visible(*bb,K::medkit).empty());
        auto available=book.drop(*bb,book.inspect(*bb,K::bread).front());CHECK(available&&available->kind()==K::bread);
        auto picked=book.pickup(*bb,*ground);CHECK(picked&&picked->kind()==K::bandage&&picked->instance()==second.instance());
        CHECK(!book.pickup(*aa,*ground));auto bread=book.pickup(*aa,*available);CHECK(bread&&bread->kind()==K::bread);
        const auto snapshot=book.snapshot();CHECK(snapshot&&snapshot->members().size()==2&&Unit::live==38);
        const auto& left=snapshot->members()[0].state;const auto& right=snapshot->members()[1].state;
        CHECK(std::none_of(left.items.begin(),left.items.end(),[](const auto& i){return i.id==6&&i.kind==K::bandage;}));
        CHECK(count(left,K::bandage)==2&&count(right,K::bandage)==31&&count(left,K::bread)==2&&count(right,K::bread)==0);
        CHECK(left.hand==source.hand&&left.items[0]==source.items[0]&&left.items[1]==source.items[1]);
        Catalog::reject=K::tin;CHECK(!book.count(*aa,K::medkit)&&!book.snapshot()&&!book.current(*snapshot)); // bad local resource is unknown, not empty
        allowed=false;CHECK(!book.checkpoint_members<personal::CheckpointMember>(*snapshot));allowed=true;
        Catalog::reject.reset();CHECK(book.count(*aa,K::medkit)==1&&book.snapshot());
    }
    CHECK(Unit::live==0);
    // An authored host-only quest transaction has one exact medkit payment,
    // one eligible native antirad reward and no arbitrary item/string grant.
    {
        Book book({profile,campaign,10,3},gate,changes,pose,reach,ri::Origin::new_members);
        auto aa=book.enroll({alice,*a,{1,source}}),bb=book.enroll({bob,*b,{1,dest}});CHECK(aa&&bb&&Unit::live==38);
        const auto am=book.inspect(*aa,K::medkit).front(),bm=book.inspect(*bb,K::medkit).front();
        const ri::QuestPayment payment{{51,1,1},0,2,1};
        auto witness=[&](const ri::Scope& scope,const resident::Link& link,const personal::Binding& key,const ri::QuestPayment& intent){
            return scope.world==3&&link.id==3&&link.socket.same(bob.socket)&&ri::same(key,*b)&&intent.key==payment.key&&intent.revision==2&&intent.sequence==1;
        };
        auto snapshot=book.snapshot();CHECK(snapshot&&book.current(*snapshot));
        CHECK(!book.exchange_medkit_for_antirad(*bb,am,payment,witness)); // another member's physical payment
        CHECK(!book.exchange_medkit_for_antirad(*aa,am,payment,witness)); // wrong bound quest participant
        CHECK(!book.exchange_medkit_for_antirad(*bb,book.inspect(*bb,K::bandage).front(),payment,witness));
        Catalog::reject=K::antirad;
        CHECK(!book.exchange_medkit_for_antirad(*bb,bm,payment,witness)&&book.current(*snapshot)&&Unit::live==38);
        Catalog::reject.reset();allowed=false;
        CHECK(!book.exchange_medkit_for_antirad(*bb,bm,payment,witness)&&book.current(*snapshot));allowed=true;
        unsigned witness_steps=0;
        const auto expires=[&](const ri::Scope& s,const resident::Link& l,const personal::Binding& b,const ri::QuestPayment& i){
            return witness(s,l,b,i)&&++witness_steps==1;
        };
        CHECK(!book.exchange_medkit_for_antirad(*bb,bm,payment,expires)&&witness_steps==2&&book.current(*snapshot)&&Unit::live==38);
        const auto freeze=[&](const ri::Scope& s,const resident::Link& l,const personal::Binding& b,const ri::QuestPayment& i){
            allowed=false;return witness(s,l,b,i);
        };
        CHECK(!book.exchange_medkit_for_antirad(*bb,bm,payment,freeze)&&book.current(*snapshot)&&Unit::live==38);allowed=true;
        CHECK(!book.exchange_medkit_for_antirad(*bb,bm,{payment.key,1,2,1},witness)); // objective != whole authored quest
        // Synchronous validation may inspect state, but no nested native mutation
        // or common-save snapshot may interleave this private owner operation.
        const auto reentrant=[&](const ri::Scope& s,const resident::Link& l,const personal::Binding& b,const ri::QuestPayment& i){
            return witness(s,l,b,i)&&!book.drop(*bb,bm)&&!book.snapshot()&&book.count(*bb)==1;
        };
        const auto receipt=book.exchange_medkit_for_antirad(*bb,bm,payment,reentrant);
        CHECK(receipt&&receipt->payment().key==payment.key&&receipt->player()==b->player()&&receipt->consumed()==bm.instance()&&receipt->reward().kind()==K::antirad);
        CHECK(receipt->reward().instance()!=bm.instance()&&book.count(*bb)==0&&book.count(*bb,K::antirad)==1&&book.count(*aa)==1);
        CHECK(!book.drop(*bb,bm)&&Unit::live==38&&!book.current(*snapshot));
        const auto retry=[&](const ri::Scope&,const resident::Link&,const personal::Binding&,const ri::QuestPayment&){return true;};
        CHECK(!book.exchange_medkit_for_antirad(*aa,am,payment,retry)); // one completion, not one reward per socket
        CHECK(!book.exchange_medkit_for_antirad(*aa,am,{payment.key,0,3,2},retry)); // a changed revision/request cannot pay same task twice
        auto final=book.snapshot();CHECK(final&&final->members()[0].state==source&&count(final->members()[1].state,K::medkit)==0&&count(final->members()[1].state,K::antirad)==1);
        // No payment when no active exact socket. Old payment remains unchanged.
        one.retire();CHECK(!book.exchange_medkit_for_antirad(*aa,am,{{52,1,1},0,1,1},retry));
    }
    CHECK(Unit::live==0);
    one=lifetime::Owner{};const resident::Link fresh_alice{2,one.mark()};
    {
        auto full=personal::starter();full.items[2].count=2;
        for(std::uint16_t id=6;id<=personal::capacity;++id)full.items.push_back({id,K::ammo9x18,1,1000,0});
        CHECK(personal::valid(full)&&full.items.size()==personal::capacity);
        Book book({profile,campaign,10,5},gate,changes,pose,reach,ri::Origin::new_members);
        const auto who=book.enroll({fresh_alice,*a,{1,full}});CHECK(who);
        auto snapshot=book.snapshot();CHECK(snapshot);
        const auto permit=[](const ri::Scope&,const resident::Link&,const personal::Binding&,const ri::QuestPayment&){return true;};
        CHECK(!book.exchange_medkit_for_antirad(*who,book.inspect(*who).front(),{{61,1,1},0,1,1},permit)); // no free portable row after debit
        CHECK(book.count(*who)==2&&book.count(*who,K::antirad)==0&&book.current(*snapshot));
    }
    CHECK(Unit::live==0);
    ri::Book<Unit> legacy({profile,campaign,10,3},gate,changes,pose,reach,ri::Origin::new_members);
    auto aa=legacy.enroll({fresh_alice,*a,{1,source}});CHECK(aa&&legacy.count(*aa,K::medkit)==1&&!legacy.count(*aa,K::tin));
    const auto permit=[](const ri::Scope&,const resident::Link&,const personal::Binding&,const ri::QuestPayment&){return true;};
    CHECK(!legacy.exchange_medkit_for_antirad(*aa,legacy.inspect(*aa).front(),{{62,1,1},0,1,1},permit)&&legacy.count(*aa)==1);
    auto counts=legacy.counts(*aa);CHECK(counts&&(*counts)[0]==1&&!(*counts)[1]&&!(*counts)[5]);
    Book duplicate({profile,campaign,10,3},gate,changes,pose,reach,ri::Origin::new_members);
    CHECK(!duplicate.enroll({fresh_alice,*a,{1,source}})&&Unit::live==1);
    std::cout<<"typed supplies: exact stack-row bookkeeping, global capacity, blocked kind, exact authored native exchange and exclusive catalogs passed\n";
}
