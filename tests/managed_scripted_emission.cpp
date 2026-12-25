#include "managed_scripted_emission.hpp"
using namespace oxrmp::managed_scripted_emission;
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
    Pulse p{{9,16,3},1,17,"local_reviewed_wfx",.5f};Ledger book;
    CHECK(valid(p)&&!book.replay(p)&&book.begin(p)&&!book.begin(p));
    CHECK(book.sheltered(p)&&book.replay(p)==Result::sheltered&&!book.begin(p));
    auto altered=p;altered.loss=.6f;CHECK(book.replay(altered)==Result::unavailable&&!book.begin(altered));
    auto next=p;++next.serial;CHECK(book.begin(next)&&book.busy());
    Condition c{.8f,10.f,0.f,.1f,.05f,2.f,true,false};auto ordinary=expected(c,.5f);
    CHECK(ordinary&&std::abs(ordinary->after-.3f)<.00001f&&book.applied(next,*ordinary));
    CHECK(book.replay(next)==Result::applied&&book.readback(next)&&!book.begin(next));
    CHECK(book.replay(p)==Result::unavailable&&!book.begin(p));
    auto last=next;++last.serial;CHECK(book.begin(last));auto chance=expected(c,1.f);
    CHECK(chance&&chance->after==.05f&&chance->invulnerable==12.f&&book.applied(last,*chance));
    auto death=last;++death.serial;CHECK(book.begin(death));c.hp=.05f;auto terminal=expected(c,1.f);
    CHECK(terminal&&terminal->after==-.01f&&book.applied(death,*terminal));
    auto fault=death;++fault.serial;CHECK(book.begin(fault));book.fault(fault);CHECK(book.replay(fault)==Result::recovery&&!book.busy());
    auto blocked=fault;++blocked.serial;CHECK(!book.begin(blocked));
    auto world=fault;++world.world.generation;world.serial=1;CHECK(book.begin(world)&&book.sheltered(world));
    CHECK(book.replay(fault)==Result::unavailable&&!book.begin(fault));
    c.hp=.5f;c.invulnerable=12.f;auto shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    c.invulnerable=0.f;c.god=true;shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    c.god=false;c.harmable=false;shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    CHECK(!expected(c,2.f));
    return 0;
}
