#include "resident_inventory.hpp"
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
    auto saved=personal::starter();auto stack=std::find_if(saved.items.begin(),saved.items.end(),[](auto& i){return i.kind==personal::Kind::medkit;});
    CHECK(stack!=saved.items.end());stack->count=32;
    auto source=personal::starter();auto guard=[](const ri::Scope&){return true;};
    auto pose=[](const resident::Link& link)->std::optional<ri::Point>{if(link.id==2||link.id==3)return ri::Point{1,1,1};return {};};
    auto reach=[](const ri::Point&,const ri::Point&){return true;};
    using Book=ri::Book<Kit>;
    std::optional<Book::Member> stale_member;std::optional<Book::Carry> stale_receipt;
    {
        Book book({profile,campaign,10,1},guard,guard,pose,reach);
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
    Book fresh({profile,campaign,10,3},guard,guard,pose,reach);
    auto aa=fresh.enroll({alice,*a,{1,source}});CHECK(aa&&Kit::live==1&&stale_member&&stale_receipt);
    CHECK(!fresh.drop(*stale_member,*stale_receipt)&&!fresh.drop(*aa,*stale_receipt)&&Kit::live==1);
    std::cout<<"resident bag contract: capacity, failure atomicity, reentry and teardown passed\n";
}
