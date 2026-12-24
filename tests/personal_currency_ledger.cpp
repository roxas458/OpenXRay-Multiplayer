#include "personal_currency_ledger.hpp"
#include <iostream>
using namespace oxrmp;namespace c=personal_currency;namespace gs=guest_story;namespace li=live_inventory;namespace p=personal;
#define CHECK(x) do{if(!(x)){std::cerr<<"currency ledger line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{11,12},{13,14}};const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"wallet"),wire_version};
    const auto member=p::bind_guest(profile,{9,10},{15,16});CHECK(member);
    lifetime::Owner scene,actor,owner,lease,npc,npc2;int sc=0,ac=0,io=0,inv=0,client=0;
    const gs::Scope exact{gs::Role::host_participant,profile,world,*member,{17,18},21,2,1,71,42,scene.mark(),actor.mark(),owner.mark(),lease.mark(),&sc,&ac,&ac,&io,&inv,&client};
    p::State state;state.money=100;const li::Source source{profile,member->campaign(),{campaign_level_id(profile.adapter),111,500},*member,1,state};
    auto yes=[](const gs::Scope&,const li::Source&){return true;};auto deny=[](const gs::Scope&,const c::Context&,const c::Change&){return false;};
    auto allow=[](const gs::Scope&,const c::Context&,const c::Change&){return true;};
    auto ledger=c::Ledger::restore(exact,source,state,yes);CHECK(ledger&&ledger->checkpoint_balance(exact,state)==100);
    auto old=source;old.state.money.reset();CHECK(!c::Ledger::restore(exact,old,old.state,yes));
    c::Context ctx{33,0,1,1,12,npc.mark()};
    CHECK(!ledger->prepare(exact,ctx,{c::Kind::npc_debit,101},allow)); // insufficient, nonce consumed
    CHECK(!ledger->prepare(exact,ctx,{c::Kind::npc_debit,10},allow));
    ++ctx.sequence;CHECK(!ledger->prepare(exact,ctx,{c::Kind::npc_debit,10},deny));CHECK(!ledger->prepare(exact,ctx,{c::Kind::npc_debit,10},allow));
    ++ctx.sequence;auto cancellation=ledger->prepare(exact,ctx,{c::Kind::mint_credit,1},allow);CHECK(cancellation&&ledger->cancel_before_write(*cancellation,exact,allow));
    CHECK(ledger->checkpoint_balance(exact,state)==100&&!ledger->prepare(exact,ctx,{c::Kind::mint_credit,1},allow));
    ++ctx.sequence;auto ticket=ledger->prepare(exact,ctx,{c::Kind::npc_debit,30},allow);CHECK(ticket);
    auto plan=ledger->amounts(*ticket);CHECK(plan&&plan->before==100&&plan->after==70&&!ledger->checkpoint_balance(exact,state));
    std::uint32_t local=100,server=101;CHECK(!c::BalanceFields::prepare(local,server,*plan));server=100;
    auto fields=c::BalanceFields::prepare(local,server,*plan);CHECK(fields);CHECK(!ledger->commit(*ticket,exact,*fields,allow)&&local==100&&server==100); // no counterparty, no payment
    std::uint32_t npc_local=20,npc_server=20;
    CHECK(!c::BalanceFields::prepare_pair(local,server,*plan,local,npc_server,{c::Kind::npc_debit,30}));
    fields=c::BalanceFields::prepare_pair(local,server,*plan,npc_local,npc_server,{c::Kind::npc_debit,30});CHECK(fields);
    auto receipt=ledger->commit(*ticket,exact,*fields,allow);
    CHECK(receipt&&receipt->same(ctx,{c::Kind::npc_debit,30},*plan)&&local==70&&server==70&&npc_local==50&&npc_server==50&&!ledger->commit(*ticket,exact,*fields,allow));
    const c::Amounts counter{20,50};CHECK(receipt->counterparty()==counter);
    std::uint32_t fake_local=100,fake_server=100,fake_npc_local=20,fake_npc_server=20;
    auto impostor=c::BalanceFields::prepare_pair(fake_local,fake_server,*plan,fake_npc_local,fake_npc_server,{c::Kind::npc_debit,30});
    CHECK(impostor&&impostor->commit()&&!ledger->finish(*ticket,*receipt,exact,*impostor,allow,allow));
    CHECK(!ledger->finish(*ticket,*receipt,exact,*fields,allow,deny)&&!ledger->checkpoint_balance(exact,state)); // remote pending
    CHECK(ledger->finish(*ticket,*receipt,exact,*fields,allow,allow));state.money=70;CHECK(ledger->checkpoint_balance(exact,state)==70&&!ledger->finish(*ticket,*receipt,exact,*fields,allow,allow));
    ++ctx.sequence;auto credit=ledger->prepare(exact,ctx,{c::Kind::mint_credit,50},allow);CHECK(credit);
    fields=c::BalanceFields::prepare(local,server,*ledger->amounts(*credit));CHECK(fields&&ledger->commit(*credit,exact,*fields,allow)&&local==120&&server==120);
    CHECK(ledger->fail(*credit,exact,*fields,allow)&&local==70&&server==70&&!ledger->checkpoint_balance(exact,state)); // rolled back, still fenced
    ++ctx.sequence;CHECK(!ledger->prepare(exact,ctx,{c::Kind::mint_credit,1},allow));
    CHECK(!c::plan(std::nullopt,{c::Kind::mint_credit,1})&&!c::plan(UINT32_MAX,{c::Kind::mint_credit,1})&&!c::plan(0,{c::Kind::npc_debit,1}));
    CHECK(c::plan(0,{c::Kind::npc_credit,1})->after==1&&c::plan(UINT32_MAX,{c::Kind::npc_debit,UINT32_MAX})->after==0);
    std::uint32_t low_npc=0,low_npc_server=0;CHECK(!c::BalanceFields::prepare_pair(local,server,{70,80},low_npc,low_npc_server,{c::Kind::npc_credit,10}));
    npc_local=npc_server=100;auto pair_fields=c::BalanceFields::prepare_pair(local,server,{70,80},npc_local,npc_server,{c::Kind::npc_credit,10});CHECK(pair_fields&&pair_fields->commit()&&local==80&&server==80&&npc_local==90&&npc_server==90);
    CHECK(pair_fields->rollback()&&local==70&&server==70&&npc_local==100&&npc_server==100);
    std::uint32_t pair_l=70,pair_s=70,pair_nl=100,pair_ns=100;
    auto bad_pair=c::BalanceFields::prepare_pair(pair_l,pair_s,{70,80},pair_nl,pair_ns,{c::Kind::npc_credit,10});
    CHECK(bad_pair&&bad_pair->commit());pair_ns=91;
    CHECK(!bad_pair->rollback()&&pair_l==80&&pair_s==80&&pair_nl==90&&pair_ns==91);
    auto divergent=c::BalanceFields::prepare(local,server,{70,80});CHECK(divergent&&divergent->commit());server=99;CHECK(!divergent->rollback()&&local==80&&server==99); // no guessed rollback
    auto current=c::Ledger::restore(exact,source,source.state,yes);CHECK(current);ctx.sequence=1;auto pending=current->prepare(exact,ctx,{c::Kind::mint_credit,1},allow);CHECK(pending);
    npc.retire();local=server=100;auto stale=c::BalanceFields::prepare(local,server,{100,101});CHECK(stale&&!current->commit(*pending,exact,*stale,allow)&&local==100&&server==100);
    std::cout<<"PERSONAL_CURRENCY_LEDGER_OK one-use exact quest/owner context, mirrored native amount, remote/canonical fence, inverse or recovery\n";
}
