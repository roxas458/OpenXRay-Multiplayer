#include "managed_guest_attribution.hpp"
#include <iostream>
using namespace oxrmp;
namespace ga=managed_guest_attribution;
#define CHECK(x) do{if(!(x)){std::cerr<<"guest attribution line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
void chunk(ga::Bytes& root,std::uint32_t tag,const ga::Bytes& b){ga::detail::put(root,tag,4);ga::detail::put(root,b.size(),4);root.insert(root.end(),b.begin(),b.end());}
int main(){
    const ga::Context context{{{11,12},{31,32}},{51,52}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(context.world,"test"),wire_version};
    const auto member=personal::bind_guest(profile,context.campaign,{61,62}),other=personal::bind_guest(profile,context.campaign,{71,72});CHECK(member&&other);
    lifetime::Owner lease,role,child,reused_role,reused_child;
    ga::Source source{lease.mark(),role.mark(),child.mark(),1};
    ga::Target target{9,10,11,12,13,14,15,16,17,2,18};CHECK(source.valid()&&target.valid());
    ga::Ledger ledger;CHECK(ledger.writer(context)&&ledger.writer(context)->empty());
    auto attempt=ledger.begin(context,*member,source,target,.9973f);CHECK(attempt&&ledger.pending()&&ledger.blocked()&&!ledger.writer(context));
    CHECK(!ledger.begin(context,*member,source,target,.9973f)); // actual one-shot native receipt remains reserved
    ga::Ledger foreign_ledger;auto foreign=foreign_ledger.begin(context,*member,source,target,.9973f);CHECK(foreign);
    CHECK(!foreign_ledger.commit(*attempt,context,source,target,.7f,true)); // not another ledger's ordinal/token
    CHECK(foreign_ledger.fault(*foreign));
    auto recycled=target;recycled.destroy_revision++;CHECK(!ledger.commit(*attempt,context,source,recycled,.7f,true));
    auto new_source=source;new_source.child=reused_child.mark();CHECK(!ledger.commit(*attempt,context,new_source,target,.7f,true));
    auto wrong=context;wrong.world.graph[0]++;CHECK(!ledger.commit(*attempt,wrong,source,target,.7f,true));
    auto first=ledger.commit(*attempt,context,source,target,.712345f,true);CHECK(first&&first->member==member->player()&&first->ordinal==1&&!ledger.blocked());
    CHECK(!ledger.commit(*attempt,context,source,target,.4f,true)&&!ledger.begin(context,*member,source,target,.7f));
    auto exact=ledger.writer(context);CHECK(exact&&!exact->empty()&&exact->size()==ga::header_size+ga::row_size+ga::checksum_size);
    CHECK(!ledger.writer(wrong)&&!ledger.writer({}));
    auto decoded=ga::decode(exact->data(),exact->size());CHECK(decoded&&decoded->context==context&&decoded->entries.size()==1&&decoded->entries.front()==*first);
    ga::Bytes stock;chunk(stock,0,{7,0,0,0});chunk(stock,9,{0});CHECK(ga::inspect_root(stock.data(),stock.size()).state==ga::Load::absent);
    auto prior=stock;chunk(prior,ga::chunk_tag,*exact);auto read=ga::inspect_root(prior.data(),prior.size());CHECK(read.state==ga::Load::present&&read.snapshot&&read.snapshot->entries.front()==*first);
    auto malformed=prior;chunk(malformed,ga::chunk_tag,*exact);CHECK(ga::inspect_root(malformed.data(),malformed.size()).state==ga::Load::broken);
    malformed=stock;chunk(malformed,ga::chunk_tag|0x80000000u,*exact);CHECK(ga::inspect_root(malformed.data(),malformed.size()).state==ga::Load::broken);
    malformed=prior;malformed.back()^=1;CHECK(ga::inspect_root(malformed.data(),malformed.size()).state==ga::Load::broken);
    // Native census birth changes even for a recycled numeric engine target.
    source.serial=2;recycled=target;recycled.incarnation++;recycled.destroy_revision++;recycled.frame++;
    auto next=ledger.begin(context,*member,source,recycled,.9f);CHECK(next);
    auto second=ledger.commit(*next,context,source,recycled,.8f,true);CHECK(second&&second->ordinal==2&&second->target.incarnation!=first->target.incarnation);
    auto current=ledger.writer(context);CHECK(current&&*current!=*exact);
    auto stale_role=source;stale_role.role=reused_role.mark();stale_role.serial=1;
    CHECK(!ledger.begin(context,*other,stale_role,target,.5f)); // previous exact role still alive
    role.retire();CHECK(!source.valid());
    auto uncertain=ledger.begin(context,*other,stale_role,target,.5f);CHECK(uncertain);
    CHECK(!ledger.commit(*uncertain,context,stale_role,target,0.f,true)); // incoherent actual terminal readback
    CHECK(ledger.fault(*uncertain)&&ledger.blocked()&&!ledger.writer(context));
    // Actual stock reader rollback replaces history, not append/replay; the
    // previous native role's receipt or stale Attempt cannot be used again.
    ledger.begin_native_load();CHECK(ledger.blocked()&&!ledger.writer(context));
    CHECK(ledger.restore(ga::inspect_root(prior.data(),prior.size()),context));
    CHECK(ledger.writer(context)==exact&&!ledger.commit(*uncertain,context,stale_role,target,.1f,true));
    stale_role.serial++;CHECK(!ledger.begin(context,*other,stale_role,target,.5f)); // actual old role must retire across native load
    lease.retire();reused_role.retire();child.retire();CHECK(!ledger.begin(context,*member,source,target,.5f));
    lifetime::Owner new_lease,new_role,new_child;ga::Source returning{new_lease.mark(),new_role.mark(),new_child.mark(),1};
    auto new_history=ledger.begin(context,*other,returning,target,.4f);CHECK(new_history);
    auto third=ledger.commit(*new_history,context,returning,target,.3f,true);CHECK(third&&third->ordinal==2&&third->member==other->player());
    ledger.begin_native_load();CHECK(!ledger.restore(ga::inspect_root(prior.data(),prior.size()),wrong)&&ledger.blocked());
    ledger.begin_native_load();CHECK(ledger.restore(ga::inspect_root(stock.data(),stock.size()),context)&&ledger.writer(context)->empty()); // old save: absent, not fabricated hit
    // A terminal record is representable for a future actual native death
    // proof, but this portable fixture never invokes stock Die or quest scripts.
    ga::Snapshot native_terminal{context,{{1,member->player(),target,.1f,0.f,false}}};auto terminal_bytes=ga::encode(native_terminal);
    const auto terminal=ga::decode(terminal_bytes.data(),terminal_bytes.size());
    CHECK(terminal&&terminal->entries.front()==native_terminal.entries.front());
    ga::Snapshot full{context,{}};full.entries.reserve(ga::capacity);
    for(std::size_t i=0;i<ga::capacity;++i){auto row=*first;row.ordinal=i+1;full.entries.push_back(row);}
    ledger.begin_native_load();CHECK(ledger.restore({ga::Load::present,std::move(full)},context));
    new_role.retire();lifetime::Owner final_role,final_child,final_lease;
    CHECK(!ledger.begin(context,*member,{final_lease.mark(),final_role.mark(),final_child.mark(),1},target,.6f)); // capacity denies before stock mutation
    CHECK(!ledger.blocked()&&ledger.writer(context));
    ledger.new_native_game();CHECK(!ledger.blocked()&&!ledger.has_history());
    std::cout<<"MANAGED_GUEST_ATTRIBUTION_OK stable personal GUID, exact local target receipt, prior stock history and no replay\n";
}
