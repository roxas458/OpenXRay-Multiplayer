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
    lifetime::Owner lease,role,child,reused_role,reused_child,tx,second_tx,stale_tx;
    ga::Source source{lease.mark(),role.mark(),child.mark(),1,tx.mark()};
    ga::Target target{9,10,11,12,13,14,15,16,17,2,18};CHECK(source.valid()&&target.valid());
    ga::Ledger ledger;CHECK(ledger.ready(context)&&ledger.writer(context)&&ledger.writer(context)->empty());
    auto attempt=ledger.begin(context,*member,source,target,.9973f);CHECK(attempt&&ledger.pending()&&ledger.blocked()&&!ledger.ready(context)&&!ledger.writer(context));
    CHECK(!ledger.begin(context,*member,source,target,.9973f)); // actual one-shot native receipt remains reserved
    CHECK(!ledger.commit(*attempt,context,source,target,.7f,true)); // a detached or merely reserved receipt cannot commit
    auto wrong_tx=source;wrong_tx.transaction=stale_tx.mark();
    CHECK(!ledger.enter_native_mutation(*attempt,*member,wrong_tx,target,.9973f));
    CHECK(ledger.enter_native_mutation(*attempt,*member,source,target,.9973f));
    CHECK(!ledger.enter_native_mutation(*attempt,*member,source,target,.9973f)&&!ledger.cancel(*attempt)); // no denial/retry after native mutation begins
    ga::Ledger foreign_ledger;auto foreign=foreign_ledger.begin(context,*member,source,target,.9973f);CHECK(foreign);
    CHECK(!foreign_ledger.commit(*attempt,context,source,target,.7f,true)); // not another ledger's ordinal/token
    CHECK(foreign_ledger.fault(*foreign));
    auto recycled=target;recycled.destroy_revision++;CHECK(!ledger.commit(*attempt,context,source,recycled,.7f,true));
    auto new_source=source;new_source.child=reused_child.mark();CHECK(!ledger.commit(*attempt,context,new_source,target,.7f,true));
    auto wrong=context;wrong.world.graph[0]++;CHECK(!ledger.commit(*attempt,wrong,source,target,.7f,true));
    auto first=ledger.commit(*attempt,context,source,target,.712345f,true);CHECK(first&&first->member==member->player()&&first->ordinal==1&&!ledger.blocked());
    CHECK(!ledger.commit(*attempt,context,source,target,.4f,true)&&!ledger.begin(context,*member,source,target,.7f));
    auto exact=ledger.writer(context);CHECK(exact&&!exact->empty()&&exact->size()==ga::header_size+ga::row_size+ga::checksum_size);
    CHECK(!ledger.ready(wrong)&&!ledger.writer(wrong)&&!ledger.writer({}));
    auto decoded=ga::decode(exact->data(),exact->size());CHECK(decoded&&decoded->context==context&&decoded->entries.size()==1&&decoded->entries.front()==*first);
    ga::Bytes stock;chunk(stock,0,{7,0,0,0});chunk(stock,9,{0});CHECK(ga::inspect_root(stock.data(),stock.size()).state==ga::Load::absent);
    auto prior=stock;chunk(prior,ga::chunk_tag,*exact);auto read=ga::inspect_root(prior.data(),prior.size());CHECK(read.state==ga::Load::present&&read.snapshot&&read.snapshot->entries.front()==*first);
    auto malformed=prior;chunk(malformed,ga::chunk_tag,*exact);CHECK(ga::inspect_root(malformed.data(),malformed.size()).state==ga::Load::broken);
    malformed=stock;chunk(malformed,ga::chunk_tag|0x80000000u,*exact);CHECK(ga::inspect_root(malformed.data(),malformed.size()).state==ga::Load::broken);
    malformed=prior;malformed.back()^=1;CHECK(ga::inspect_root(malformed.data(),malformed.size()).state==ga::Load::broken);
    // Native census birth changes even for a recycled numeric engine target.
    source.serial=2;source.transaction=second_tx.mark();recycled=target;recycled.incarnation++;recycled.destroy_revision++;recycled.frame++;
    auto next=ledger.begin(context,*member,source,recycled,.9f);CHECK(next);
    CHECK(ledger.enter_native_mutation(*next,*member,source,recycled,.9f));
    auto second=ledger.commit(*next,context,source,recycled,.8f,true);CHECK(second&&second->ordinal==2&&second->target.incarnation!=first->target.incarnation);
    auto current=ledger.writer(context);CHECK(current&&*current!=*exact);
    CHECK(!ledger.fault_committed(*first,source)); // stale event cannot poison current transaction
    auto stale_role=source;stale_role.role=reused_role.mark();stale_role.serial=1;
    CHECK(!ledger.begin(context,*other,stale_role,target,.5f)); // previous exact role still alive
    role.retire();CHECK(!source.valid());
    CHECK(!ledger.begin(context,*other,stale_role,target,.5f)); // a still-bound lease cannot adopt a different member
    lease.retire();child.retire();
    lifetime::Owner other_lease,other_child,other_tx;
    stale_role.lease=other_lease.mark();stale_role.child=other_child.mark();stale_role.transaction=other_tx.mark();
    auto uncertain=ledger.begin(context,*other,stale_role,target,.5f);CHECK(uncertain);
    CHECK(ledger.enter_native_mutation(*uncertain,*other,stale_role,target,.5f));
    CHECK(!ledger.commit(*uncertain,context,stale_role,target,0.f,true)); // incoherent actual terminal readback
    CHECK(ledger.fault(*uncertain)&&ledger.blocked()&&!ledger.writer(context));
    // Actual stock reader rollback replaces history, not append/replay; the
    // previous native role's receipt or stale Attempt cannot be used again.
    ledger.begin_native_load();CHECK(ledger.blocked()&&!ledger.writer(context));
    CHECK(ledger.restore(ga::inspect_root(prior.data(),prior.size()),context));
    CHECK(ledger.writer(context)==exact&&!ledger.commit(*uncertain,context,stale_role,target,.1f,true));
    stale_role.serial++;CHECK(!ledger.begin(context,*other,stale_role,target,.5f)); // actual old role must retire across native load
    other_lease.retire();reused_role.retire();other_child.retire();CHECK(!ledger.begin(context,*member,source,target,.5f));
    lifetime::Owner new_lease,new_role,new_child,new_tx,cancelled_tx;ga::Source returning{new_lease.mark(),new_role.mark(),new_child.mark(),1,new_tx.mark()};
    auto denied=returning;denied.transaction=cancelled_tx.mark();
    auto pristine=ledger.begin(context,*other,denied,target,.4f);CHECK(pristine&&ledger.cancel(*pristine)&&!ledger.blocked());
    CHECK(!ledger.begin(context,*other,denied,target,.4f)&&!ledger.enter_native_mutation(*pristine,*other,denied,target,.4f));
    returning.serial=2;
    auto new_history=ledger.begin(context,*other,returning,target,.4f);CHECK(new_history);
    CHECK(ledger.enter_native_mutation(*new_history,*other,returning,target,.4f));
    auto third=ledger.commit(*new_history,context,returning,target,.3f,true);CHECK(third&&third->ordinal==2&&third->member==other->player());
    CHECK(ledger.fault_committed(*third,returning)&&ledger.blocked()&&!ledger.writer(context)); // exact final gear release fault after both effects
    ledger.begin_native_load();CHECK(!ledger.restore(ga::inspect_root(prior.data(),prior.size()),wrong)&&ledger.blocked());
    ledger.begin_native_load();CHECK(ledger.restore(ga::inspect_root(stock.data(),stock.size()),context)&&ledger.writer(context)->empty()); // old save: absent, not fabricated hit
    // A terminal record is representable for a future actual native death
    // proof, but this portable fixture never invokes stock Die or quest scripts.
    ga::Snapshot native_terminal{context,{{1,member->player(),target,.1f,0.f,false}}};auto terminal_bytes=ga::encode(native_terminal);
    const auto terminal=ga::decode(terminal_bytes.data(),terminal_bytes.size());
    CHECK(terminal&&terminal->entries.front()==native_terminal.entries.front());
    CHECK(terminal_bytes[4]==1&&ga::encode(*terminal)==terminal_bytes&&!terminal->entries.front().death);
    // A real canonical corpse readback is -1 with both original stock death
    // clocks. V2 can mix legacy unknown and positively witnessed deaths.
    ga::Snapshot witnessed{context,{*first,native_terminal.entries.front()}};
    witnessed.entries.back().ordinal=2;
    witnessed.entries.back().after=-1.f;
    witnessed.entries.back().death=ga::NativeDeath{123456789,68012};
    auto witness_bytes=ga::encode(witnessed);
    CHECK(witness_bytes.size()==ga::header_size+2*ga::death_row_size+ga::checksum_size&&witness_bytes[4]==2);
    auto observed=ga::decode(witness_bytes.data(),witness_bytes.size());
    CHECK(observed&&observed->entries==witnessed.entries&&!observed->entries.front().death&&ga::encode(*observed)==witness_bytes);
    auto invalid=witnessed;invalid.entries.back().death->level_time=0;CHECK(ga::encode(invalid).empty());
    invalid=witnessed;invalid.entries.back().alive=true;CHECK(ga::encode(invalid).empty());
    invalid=witnessed;invalid.entries.back().after=.1f;CHECK(ga::encode(invalid).empty());
    auto corrupt=witness_bytes;
    const auto refresh_checksum=[](ga::Bytes& b){const auto checksum=ga::detail::checksum(b.data(),b.size()-ga::checksum_size);for(unsigned n=0;n<8;++n)b[b.size()-ga::checksum_size+n]=static_cast<std::uint8_t>(checksum>>(8*n));};
    corrupt[ga::header_size+ga::row_size+1]=1;refresh_checksum(corrupt); // unknown first row must have zero payload
    CHECK(!ga::decode(corrupt.data(),corrupt.size()));
    corrupt=witness_bytes;corrupt[ga::header_size+ga::death_row_size+ga::row_size]=0;refresh_checksum(corrupt); // no flag can hide real clocks
    CHECK(!ga::decode(corrupt.data(),corrupt.size()));
    lifetime::Owner death_lease,death_role,death_child,death_tx;
    ga::Source death_source{death_lease.mark(),death_role.mark(),death_child.mark(),1,death_tx.mark()};
    ga::Ledger death_ledger;
    auto final_attempt=death_ledger.begin(context,*member,death_source,target,.4f);
    CHECK(final_attempt&&death_ledger.enter_native_mutation(*final_attempt,*member,death_source,target,.4f));
    CHECK(!death_ledger.commit(*final_attempt,context,death_source,target,0.f,false)); // no new legacy unknown death
    CHECK(!death_ledger.commit(*final_attempt,context,death_source,target,-1.f,false)); // no naked terminal HP
    const auto final_death=death_ledger.commit(*final_attempt,context,death_source,target,-1.f,false,witnessed.entries.back().death);
    CHECK(final_death&&final_death->death==witnessed.entries.back().death);
    const auto saved_death=death_ledger.writer(context);CHECK(saved_death&&saved_death->at(4)==2);
    death_ledger.begin_native_load();CHECK(death_ledger.restore(ga::inspect_root(prior.data(),prior.size()),context)&&death_ledger.writer(context)==exact);
    // Portable ledger scope regression: an already-paid flight's later
    // contact uses an independent live mark, not its retired source gear
    // journal. This checks durable receipt identity/codec, not stock death.
    lifetime::Owner flight_lease,flight_role,flight_child,paid_gear,paid_flight;
    ga::Source paid_source{flight_lease.mark(),flight_role.mark(),flight_child.mark(),9,paid_gear.mark()};
    ga::Source flight_source{flight_lease.mark(),flight_role.mark(),flight_child.mark(),10,paid_flight.mark(),ga::SourceDomain::flight};
    ga::Ledger flight_ledger;
    auto paid=flight_ledger.begin(context,*member,paid_source,target,.6f);
    CHECK(paid&&flight_ledger.enter_native_mutation(*paid,*member,paid_source,target,.6f));
    CHECK(flight_ledger.commit(*paid,context,paid_source,target,.4f,true));
    paid_gear.retire();CHECK(!paid_source.valid()&&flight_source.valid());
    auto later_target=target;later_target.frame++;
    auto later=flight_ledger.begin(context,*member,flight_source,later_target,.4f);CHECK(later);
    auto wrong_domain=flight_source;wrong_domain.domain=ga::SourceDomain::gear;
    CHECK(!flight_ledger.enter_native_mutation(*later,*member,wrong_domain,later_target,.4f));
    CHECK(flight_ledger.enter_native_mutation(*later,*member,flight_source,later_target,.4f));
    CHECK(!flight_ledger.commit(*later,context,wrong_domain,later_target,-1.f,false,witnessed.entries.back().death));
    CHECK(!flight_ledger.commit(*later,context,flight_source,later_target,-1.f,false)); // no unwitnessed actual death
    const auto flight_death=flight_ledger.commit(*later,context,flight_source,later_target,-1.f,false,witnessed.entries.back().death);
    CHECK(flight_death&&flight_death->member==member->player()&&flight_death->target==later_target&&flight_death->death);
    CHECK(!flight_ledger.begin(context,*member,flight_source,later_target,.4f)); // actual contact once
    const auto flight_save=flight_ledger.writer(context);CHECK(flight_save&&flight_save->at(4)==2);
    const auto flight_read=ga::decode(flight_save->data(),flight_save->size());
    CHECK(flight_read&&flight_read->entries.size()==2&&flight_read->entries.back()==*flight_death);
    // Actual independent local receipts for three simultaneously alive
    // role/lease pairs can alternate in the same canonical history. No
    // owner may reset an earlier serial or seize another live source.
    {
        const auto third_member=personal::bind_guest(profile,context.campaign,{81,82});CHECK(third_member);
        lifetime::Owner a_lease,a_role,a_child,a_tx,b_lease,b_role,b_child,b_tx,c_lease,c_role,c_child,c_tx;
        ga::Source a{a_lease.mark(),a_role.mark(),a_child.mark(),1,a_tx.mark()};
        ga::Source b{b_lease.mark(),b_role.mark(),b_child.mark(),1,b_tx.mark()};
        ga::Source c{c_lease.mark(),c_role.mark(),c_child.mark(),1,c_tx.mark()};
        ga::Ledger party;
        const auto commit=[&](const auto& member,const ga::Source& stamp){
            auto attempt=party.begin(context,member,stamp,target,.8f);
            return attempt&&party.enter_native_mutation(*attempt,member,stamp,target,.8f)?
                party.commit(*attempt,context,stamp,target,.7f,true):std::nullopt;
        };
        CHECK(party.ready(context,*member,a_lease.mark())&&party.ready(context,*other,b_lease.mark()));
        const auto a1=commit(*member,a),b1=commit(*other,b),c1=commit(*third_member,c);
        CHECK(a1&&b1&&c1&&a1->ordinal==1&&b1->ordinal==2&&c1->ordinal==3); // interleaved native party attribution
        CHECK(!party.ready(context,*other,a_lease.mark())&&!party.begin(context,*other,a,target,.6f));
        CHECK(!party.begin(context,*member,a,target,.6f)&&!party.begin(context,*other,b,target,.6f));
        lifetime::Owner a_second;b.serial++;auto cancelled=party.begin(context,*other,b,target,.6f);CHECK(cancelled&&party.cancel(*cancelled));
        CHECK(!party.begin(context,*other,b,target,.6f));
        ++a.serial;a.transaction=a_second.mark();const auto a2=commit(*member,a);CHECK(a2&&a2->ordinal==4);
        CHECK(!party.fault_committed(*c1,c)); // older owner cannot poison current receipt
        const auto encoded=party.writer(context);CHECK(encoded);
        const auto decoded=ga::decode(encoded->data(),encoded->size());CHECK(decoded&&decoded->entries.size()==4&&decoded->entries[1].member==other->player());
        party.begin_native_load();party.begin_native_load();CHECK(party.restore({ga::Load::present,*decoded},context));
        a_lease.retire();b_lease.retire();c_lease.retire();
        lifetime::Owner next_lease,next_role,next_child,next_tx;
        ga::Source next{next_lease.mark(),next_role.mark(),next_child.mark(),1,next_tx.mark()};
        CHECK(!party.ready(context)&&!party.begin(context,*member,next,target,.8f));
        a_role.retire();CHECK(!party.ready(context));b_role.retire();CHECK(!party.ready(context));
        c_role.retire();CHECK(party.ready(context,*member,next_lease.mark())&&commit(*member,next));
    }
    ga::Snapshot full{context,{}};full.entries.reserve(ga::capacity);
    for(std::size_t i=0;i<ga::capacity;++i){auto row=*first;row.ordinal=i+1;full.entries.push_back(row);}
    ledger.begin_native_load();CHECK(ledger.restore({ga::Load::present,std::move(full)},context));
    new_role.retire();lifetime::Owner final_role,final_child,final_lease,final_tx;
    CHECK(!ledger.begin(context,*member,{final_lease.mark(),final_role.mark(),final_child.mark(),1,final_tx.mark()},target,.6f)); // capacity denies before stock mutation
    CHECK(!ledger.blocked()&&!ledger.ready(context)&&ledger.writer(context));
    ledger.new_native_game();CHECK(!ledger.blocked()&&!ledger.has_history());
    std::cout<<"MANAGED_GUEST_ATTRIBUTION_OK stable personal GUID, exact local target receipt, prior stock history and no replay\n";
}
