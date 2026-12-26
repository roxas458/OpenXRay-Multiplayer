#include "managed_scripted_emission.hpp"
#include "original_surge_task_adapter.hpp"
#include "original_surge_shelter_roster.hpp"
using namespace oxrmp::managed_scripted_emission;
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
    Pulse p{{9,16,3,11,2},1,17,"local_reviewed_wfx",.5f};Ledger book;
    CHECK(valid(p)&&!book.replay(p)&&book.begin(p)&&!book.begin(p));
    CHECK(book.sheltered(p)&&book.replay(p)==Result::sheltered&&!book.begin(p));
    auto altered=p;altered.loss=.6f;CHECK(book.replay(altered)==Result::unavailable&&!book.begin(altered));
    auto next=p;++next.serial;CHECK(book.begin(next)&&book.busy());
    Condition c{.8f,10.f,0.f,.1f,.05f,2.f,true,false};auto ordinary=expected(c,.5f);
    CHECK(ordinary&&std::abs(ordinary->after-.3f)<.00001f&&book.applied(next,*ordinary));
    CHECK(book.replay(next)==Result::applied&&book.readback(next)&&!book.begin(next));
    // Network generation rotation and socket recreation are not native
    // world reconstruction. The same actual pulse remains spent.
    auto reopened=next;reopened.world.generation+=2;CHECK(book.replay(reopened)==Result::applied&&!book.begin(reopened));
    ++reopened.world.epoch;reopened.world.generation=1;CHECK(book.replay(reopened)==Result::applied&&book.readback(reopened)&&!book.begin(reopened));
    auto changed_receipt=reopened;changed_receipt.loss=.6f;CHECK(book.replay(changed_receipt)==Result::unavailable&&!book.begin(changed_receipt));

    CHECK(book.replay(p)==Result::unavailable&&!book.begin(p));
    auto last=next;++last.serial;CHECK(book.begin(last));auto chance=expected(c,1.f);
    CHECK(chance&&chance->after==.05f&&chance->invulnerable==12.f&&book.applied(last,*chance));
    auto death=last;++death.serial;CHECK(book.begin(death));c.hp=.05f;auto terminal=expected(c,1.f);
    CHECK(terminal&&terminal->after==-.01f&&book.applied(death,*terminal));
    auto fault=death;++fault.serial;CHECK(book.begin(fault));book.fault(fault);CHECK(book.replay(fault)==Result::recovery&&!book.busy());
    auto blocked=fault;++blocked.serial;CHECK(!book.begin(blocked));
    auto fence=fault;++fence.world.generation;fence.serial=1;CHECK(book.replay(fence)==Result::recovery&&!book.begin(fence));
    auto world=fault;++world.world.scene;world.serial=1;CHECK(book.begin(world)&&book.sheltered(world));
    CHECK(book.replay(fault)==Result::unavailable&&!book.begin(fault));
    auto restored=world;++restored.world.load;CHECK(book.begin(restored)&&book.sheltered(restored)); // real in-place stock load
    CHECK(book.replay(world)==Result::unavailable&&!book.begin(world));
    CHECK(native_load_serial()==0);native_load_completed();CHECK(native_load_serial()==1);native_load_completed();CHECK(native_load_serial()==2);
    c.hp=.5f;c.invulnerable=12.f;auto shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    c.invulnerable=0.f;c.god=true;shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    c.god=false;c.harmable=false;shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    CHECK(!expected(c,2.f));
    namespace sr=oxrmp::original_surge_shelter;
    const auto roster=sr::parse("17:1,23:0,65534:1");
    CHECK(roster&&roster->count==3&&roster->contains(17)&&roster->contains(23)&&!roster->contains(24));
    CHECK(roster->rows[0].unconditional&&!roster->rows[1].unconditional);
    CHECK(!sr::parse("")&&!sr::parse("0:1")&&!sr::parse("65535:1")&&!sr::parse("017:1"));
    CHECK(!sr::parse("17:1,17:0")&&!sr::parse("23:1,17:1")&&!sr::parse("17:2")&&!sr::parse("17:1,")&&!sr::parse("17:1, 23:0"));
    CHECK(sr::classify(false,false)==sr::Guest::outside&&sr::classify(true,false)==sr::Guest::unconditional);
    CHECK(sr::classify(false,true)==sr::Guest::conditional_unknown&&sr::classify(true,true)==sr::Guest::unconditional);
    namespace adapter=oxrmp::original_surge_task;
    CHECK(!adapter::adapt("surge_manager",adapter::source_sha1));
    const std::string unknown(adapter::source_bytes,'x');
    CHECK(!adapter::adapt(unknown,adapter::source_sha1)); // same length/digest argument is not enough
    CHECK(adapter::fingerprint("hello")==UINT64_C(0xa430d84680aabd0b));
    return 0;
}
