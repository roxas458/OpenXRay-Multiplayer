#include "resident_inventory.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
using namespace oxrmp;
namespace ri=resident_inventory;
namespace {
struct Kit{
    static inline int live=0,remaining=-1;
    ri::Point where{};
    Kit(){++live;}~Kit(){--live;}
    static bool config(){return true;}
    bool detached()const{return true;}
    static std::unique_ptr<Kit> create(){if(!remaining)return {};if(remaining>0)--remaining;return std::make_unique<Kit>();}
    void place(const ri::Point& at)noexcept{where=at;}
    ri::Point position()const noexcept{return where;}
};
#define CHECK(x) do{if(!(x)){std::cerr<<"resident inventory contract line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
}
int main(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"inventory"),wire_version};
    const personal::Guid campaign{10,11};auto a=personal::bind_guest(profile,campaign,{21,22}),b=personal::bind_guest(profile,campaign,{23,24});CHECK(a&&b);
    lifetime::Owner one,two;resident::Link alice{2,one.mark()},bob{3,two.mark()};
    auto saved=personal::starter();saved.money=2000;auto stack=std::find_if(saved.items.begin(),saved.items.end(),[](auto& i){return i.kind==personal::Kind::medkit;});
    CHECK(stack!=saved.items.end());stack->count=32;
    auto source=personal::starter();source.money=50;auto guard=[](const ri::Scope&){return true;};
    auto pose=[](const resident::Link& link)->std::optional<ri::Point>{if(link.id==2||link.id==3)return ri::Point{1,1,1};return {};};
    auto reach=[](const ri::Point&,const ri::Point&){return true;};
    using Book=ri::Book<Kit>;
    std::optional<Book::Member> stale_member;std::optional<Book::Carry> stale_receipt;
    {
        Book book({profile,campaign,10,1},guard,guard,pose,reach,ri::Origin::new_members);
        Kit::remaining=1;CHECK(!book.enroll({alice,*a,{1,saved}})&&!Kit::live&&!book.snapshot());
        Kit::remaining=-1;auto aa=book.enroll({alice,*a,{1,source}}),bb=book.enroll({bob,*b,{1,saved}});CHECK(aa&&bb&&Kit::live==33);
        auto item=book.inspect(*aa).front();auto before=book.snapshot();CHECK(before&&book.current(*before));
        CHECK(!book.transfer(*aa,item,*bb)&&Kit::live==33&&book.current(*before)); // full bag: no partial debit
        auto drop=book.drop(*aa,item);CHECK(drop&&Kit::live==33&&!book.snapshot());
        CHECK(!book.pickup(*bb,*drop)&&Kit::live==33); // no duplicate when destination can't receive
        auto again=book.pickup(*aa,*drop);CHECK(again&&again->instance()==item.instance()&&Kit::live==33);
        CHECK(!book.drop(*aa,item)); // older possession, identical object
        auto snap=book.snapshot();CHECK(snap&&snap->members()[0].state==source&&snap->members()[1].state==saved);
        stale_member=aa;stale_receipt=again;
        auto separate=[&]{return book.inspect(*aa).empty();};bool denied=false;std::thread other([&]{denied=separate();});other.join();CHECK(denied);
    }
    CHECK(Kit::live==0);
    // New checkpoint/world must contain only the loaded committed state;
    // handles from the old domain are structurally incapable of reaching it.
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("oxrmp-resident-restore-contract-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{dir};
    personal::Store store(dir);
    CHECK(store.join(*a,personal::Arrival::first).status==personal::Status::created&&store.join(*b,personal::Arrival::first).status==personal::Status::created);
    const personal::CheckpointKey key{campaign_level_id(profile.adapter),111,500};
    CHECK(store.seal_checkpoint(profile,campaign,key,{{*a,1,source},{*b,1,saved}}).status==personal::Status::created);
    bool changes=false,loaded=true;unsigned checks=0;
    auto allowed=[&](const ri::Scope&){return changes;};
    auto witness=[&](const ri::Scope& s,personal::CheckpointKey k){++checks;return loaded&&s.world==3&&ri::same_checkpoint(k,key);};
    Book fresh({profile,campaign,10,3},guard,allowed,pose,reach,ri::Origin::returning_checkpoint);
    // Fail during creation of the second member's bag. The first is not
    // published; the full staged native group is retired before retry.
    Kit::remaining=2;CHECK(!fresh.restore_checkpoint(store,key,{*a,*b},witness)&&Kit::live==0&&!fresh.snapshot());
    Kit::remaining=-1;
    const auto fail_late=[&](const ri::Scope& s,personal::CheckpointKey k){++checks;if(Kit::live)loaded=false;return loaded&&s.world==3&&ri::same_checkpoint(k,key);};
    CHECK(!fresh.restore_checkpoint(store,key,{*a,*b},fail_late)&&Kit::live==0&&!fresh.snapshot());
    loaded=true;CHECK(fresh.restore_checkpoint(store,key,{*a,*b},witness)&&Kit::live==33);
    const auto roster=fresh.snapshot();CHECK(roster&&roster->members().size()==2&&roster->members()[0].state==source&&roster->members()[1].state==saved);
    auto pairing=[&](const ri::Scope&,const resident::Link& link,const personal::Binding& who){return link.socket.same(alice.socket)&&ri::same(who,*a);};
    changes=true;auto aa=fresh.enroll_restored(alice,*a,pairing);CHECK(aa&&Kit::live==33&&stale_member&&stale_receipt);
    CHECK(!fresh.drop(*stale_member,*stale_receipt)&&!fresh.drop(*aa,*stale_receipt)&&Kit::live==33);
    std::cout<<"resident bag contract: capacity, atomic group restoration, failure, reentry and teardown passed\n";
}
