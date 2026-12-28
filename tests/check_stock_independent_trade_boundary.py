"""Preserve actual stock trade semantics and protected guest money/custody.
A future dedicated merchant provider must not bypass these existing invariants.
This source test does not claim that provider/UI already exists.
"""
import sys
from pathlib import Path
r=Path(__file__).resolve().parents[1]
src=Path(sys.argv[1])/"src"
def read(p):return p.read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
money=read(src/"xrGame"/"InventoryOwner.cpp")
limited=money.split("void CInventoryOwner::set_money(",1)[1]
ordered(limited,"if (InfinitiveMoney())","m_money = _max(m_money, amount)","else","m_money = amount","if (bSendEvent)","GE_MONEY","packet.w_u32(m_money)")
profile=read(src/"xrServerEntities"/"specific_character.cpp")
ordered(profile,"MoneyDef().min_money","MoneyDef().max_money","MoneyDef().inf_money",'"infinitive"')
stock=read(src/"xrGame"/"trade2.cpp")
transfer=stock[stock.index("void CTrade::TransferItem("):stock.index("CInventory& CTrade::GetTradeInv")]
ordered(transfer,"GetItemPrice(pItem, bBuying, bFree)","on_before_sell","on_before_buy","GE_TRADE_SELL","u_EventSend","set_money","GE_TRADE_BUY","u_EventSend","set_money","BuyArtefact","Actor()->callback(GameObject::eTradeSellBuyItem)")
price=stock[stock.index("u32 CTrade::GetItemPrice("):]
ordered(price,"pItem->Cost()","pItem->GetCondition()","RELATION_REGISTRY().GetAttitude","trade_parameters().enabled(CTradeParameters::action_buy(0)","trade_parameters().enabled(CTradeParameters::action_sell(0)","friend_factor()","enemy_factor()")
stock_ui=read(src/"xrGame"/"ui"/"UIActorMenuTrade.cpp")
ordered(stock_ui,"m_pPartnerInvOwner->StartTrading()","m_actor_trade->StartTradeEx(m_pPartnerInvOwner)","m_partner_trade->StartTradeEx(m_pActorInvOwner)")
assert "ActorMenu->SetMenuMode(mmTrade)" in read(src/"xrGame"/"UIGameSP.cpp")
adapter=r/"adapters"/"openxray16"
provider=read(adapter/"personal_currency_native.inc")
ordered(provider,"static bool finite(","SpecificCharacter().get_sd()","!data->money_def.inf_money","managed_npc_source(","!finite(npc)","npc->m_money!=stalker->m_dwMoney","managed_transfer(","counterparty.money","BalanceFields::prepare_pair","fields->commit()","audited_npc","fields->after()")
ordered(provider,"managed_observed_wallet_change(","apply&&!tq::native::transaction_active()","if(reward.from_contact||reward.to_contact)","return npc&&NativeFields::managed_transfer","return NativeFields::managed_mint")
patch=read(r/"tools"/"patch_native_guest_runtime.py")
ordered(patch,'change("xrServer_process_event.cpp"', 'engine_exclude_connect(this,destination,ID_to_entity(destination))','change(f"xrServer_process_event_{name}.cpp"','engine_exclude_connect(this,id_parent,ID_to_entity(id_parent))','change("xrServer_process_event_ownership.cpp"','engine_exclude_connect(this,id_parent,ID_to_entity(id_parent))')
ground=read(adapter/"ground_loot_native.inc")
ordered(ground,"npc_handoff_client_take(","event==GE_OWNERSHIP_TAKE","npc_receiver(","stalker->IsTalking()","stalker->IsTrading()","poll_npc_handoff(","target->generate_take_event(obj)")
print("STOCK_TRADE_BOUNDARY_SOURCE_OK finite and infinite money distinction, original actor callbacks/price, protected native IDs; independent guest merchant trade remains unverified")
