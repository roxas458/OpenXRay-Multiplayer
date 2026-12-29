"""Original mechanic quote, actual protected native item/cash transaction, exact OI receipt.
Optional private archived metadata verifies the authored callbacks; never emits retail scripts.
"""
from pathlib import Path
import argparse, hashlib, re, zipfile
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);p.add_argument('--scripts',type=Path);p.add_argument('--configs',type=Path);args=p.parse_args()
r=Path(__file__).resolve().parents[1]
A='adapters/openxray16/'
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token;at+=len(token)
rules=read('core/include/oxrmp/native_repair.hpp')
ordered(rules,'struct Quote','wear{},price{},money{}','q.price<=q.money','row.condition_bits','if(flags&1)return .65','if(flags&2)return .8','if(flags&4)return .9','actual==1.',
        'std::floor(double(cost)*(1.-double(wear))*.6*percent)','row.id==q.logical','money==q.money','bool(prior.outfit)!=bool(prior.native_worn)','exact_jacket_condition(*row,1.f)','exact_pm_condition(*row,1.f)','next.native_worn->condition_bits=*row->condition_bits','next.money=q.money-q.price')
source=read(A+'stock_repair_native.hpp')
ordered(source,'inventory_upgrades.script",8308','misc\\stalkers_upgrade_info.ltx','zat_a23_actor_has_access_card_to_testing_workshop','zat_b3_tech_discount_2','zat_b3_tech_discount_1',
        'cop_resource("$game_config$"','{6318,6530,1','{6625,6828,1','{7491,7641,2','{7693,7922,2','{7952,8242,2','{8274,8306,1','src::code(scratch.vm,1,range.count)',
        'expected_condlist','discount_condlist','digest==which.digest','can_repair_item","effect_repair_item","can_upgrade_item","setup_discounts","mech_discount',
        'lua_rawequal(vm,fn[0],payment)','cur_price_percent','expected_condlist(vm,config,*q->mechanic)','src::resolve(vm,fn[2],"db")','exact_binding(vm,lua_gettop(vm),q->canonical)',
        'lua_cpcall(vm,inspect','story.HasInfo(flags[n])','native_repair::discount(mask,*q.percent)')
# Only the wrapper-compile scratch VM uses lua_pcall. No live repair callback
# execution and no temporary db.actor substitution.
assert 'lua_pcall(vm' not in source and 'lua_setfield' not in source and 'give_money(' not in source
reg=read(A+'remote_inventory_registry.inc')
ordered(reg,'remote_repair_contact','RayPick(eye.origin','npc->IsTalking()','npc->IsTrading()',
        'IsTradeEnabled()','upgrade_mechanic()','stock_repair_native::mechanic_at','OXRMP_SpecificCharacterId()','tfGetRelationType(&a)','host_world_row(stock','geom::visible','stock_registered_contact::review','current_discount(*g_actor,*mechanic)',
        'remote_repair_offer','ruck->repair_quote','remote_repair_readiness','++active.box_edition','value.repair_quote=active.repair_offer->quote',
        'remote_inventory_repair','offer->quote==*readiness.repair_quote','remote_repair_offer(r,before,step)','remote_inventory_peers','merchant->get_money()!=npc->m_dwMoney',
        'gear::journal().begin','bag.repair_passive','same_independent_equipment_peers','g_actor->get_money()!=host_money','merchant->get_money()!=npc_money','custody.note_repair',
        'remote_inventory_capture','gear::journal().finish','reply.native_repair_paid=offer->quote','reply.repair_money_after=*after->money')
ruck=read(A+'managed_stock_ruck.hpp')
ordered(ruck,'repair_quote(const personal::State& prior','actor_.InfinitiveMoney()','capture(actual)','owned(*u.entity,*u.ticket,u.born.mark())','const auto layout=stock_layout()','prior.hand==row.id','layout->outfit==index',
        'item.CurrPlace()!=(active?eItemPlaceSlot:eItemPlaceRuck)','personal::condition_word(item.GetCondition())','item.CInventoryItem::Cost()','native_repair::price','native_repair::project',
        'repair_passive(const personal::State& prior','repair_quote(prior','native_repair::project(prior,quote)','pm->set_repair_condition',
        'jacket->SetCondition(*wear)','unit->entity->m_fCondition=jacket->GetCondition()','jacket->row_=to','condition(*old,*target)',
        'actor_.set_money(*next->money,false)','se_.m_dwMoney=money_','capture(actual)','actor_.set_money(*prior.money,false)','condition(*target,*old)')
carrier=read(A+'managed_stock_pm.hpp')
ordered(carrier,'set_repair_condition(CSE_ALifeItem& base','exact(base,prior.id)','exact_pm_condition(expected,*wear)','this->SetCondition(*wear)',
        'base.m_fCondition=this->GetCondition()','row_=target','exact(base,target.id)','this->SetCondition(*old)','row_=prior')
durable=read(A+'managed_supply_checkpoint.hpp')
ordered(durable,'note_repair(lifetime::Mark owner','snapshot_live(*base_,owner,before)','native_repair::project(before,quote)','gift_condition_continuity(audited)',
        'jacket_expected_=*row','worn_expected_=audited.native_worn','captured_=std::move(captured)')
codec=read('core/include/oxrmp/native_guest_action.hpp')
ordered(codec,'repair_passive=0x78','repair_quote,native_repair_paid','repair_money_after!=q.money-q.price','o.native_repair_paid&&!repair_verb(v)','repair?28:typed_box?27:',
        'put(r.value.repair_quote);put(r.value.native_repair_paid)','ack=read(d,n,28)','repair?33:0','native_repair::valid(offered)','native_repair::valid(paid)','repair_flags&2u')
transport=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(transport,'na::repair_verb(op)','source_ready','bool(o.repair_quote)','source_action','na::repair_verb(op)','follows(const na::Request',
        'na::repair_verb(req.verb)','*before.repair_quote==*reply.value.native_repair_paid','reply.value.repair_money_after!=before.repair_quote->money-before.repair_quote->price')
ui=read(A+'remote_private_bag_display.hpp')
ordered(ui,'struct Local','std::optional<native_repair::Quote> repair','painted_.local_at','selected->repair','remote_bag_action::allowed','repair_verb(verb)?action_view_->repair_quote','quote->price','verb,quote')
guard=read('core/include/oxrmp/remote_bag_action.hpp')
ordered(guard,'native_repair::matches(*actual.repair_quote,*row,image.money)','add(Verb::repair_passive)','std::optional<native_repair::Quote> repair','*choice.repair==*actual.repair_quote')
stock=(args.engine/'src/xrGame/ui/UIActorMenu_script.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'item->GetCondition() > 0.99f','inventory_upgrades.can_repair_item','inventory_upgrades.question_repair_item','void CUIActorMenu::RepairEffect_CurItem()',
        'inventory_upgrades.effect_repair_item','item->SetCondition(1.0f)')
stock=(args.engine/'src/xrGame/InventoryOwner.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'void CInventoryOwner::set_money','if (InfinitiveMoney())','m_money = amount','if (bSendEvent)','GE_MONEY')
print('NATIVE_REPAIR_SOURCE_OK: exact original authored repair callback/price and contact, signed displayed quote, actual private condition and cash, inverse/owner continuity, no host wallet.')
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:
        b=z.read('scripts/inventory_upgrades.script')
        assert len(b)==8308 and hashlib.sha1(b).hexdigest()=='d4666eb590fc7ac93f511221d78be4de7b396574'
        for start,end,required in [(6318,6530,b'math.floor(cost*(1-item_condition)*cof * cur_price_percent)'),(6625,6828,b'db.actor:money() < price'),
                                   (7491,7641,b'db.actor:give_money(-price)'),(7693,7922,b'setup_discounts()'),(7952,8242,b'xr_logic.pick_section_from_condlist'),(8274,8306,b'cur_price_percent = perc')]:
            assert required in b[start:end]
        b=z.read('scripts/xr_effects.script');assert hashlib.sha1(b).hexdigest()=='ac7e43d9d290e4cd3c7af131eb66b0f8f9a9aa63' and b'inventory_upgrades.mech_discount' in b[80104:80185]
        b=z.read('scripts/xr_logic.script');assert hashlib.sha1(b).hexdigest()=='f527796a762a0b8ad857609e2a143c5aa139881b'
if args.configs:
    with zipfile.ZipFile(args.configs) as z:
        b=z.read('configs/misc/stalkers_upgrade_info.ltx')
        assert len(b)==182969 and hashlib.sha1(b).hexdigest()=='116db74a4b715ea72988a3b1f20529f970f05219'
        body=b.split(b'[zat_a2_stalker_mechanic]',1)[1].split(b'\n[',1)[0]
        line=next(l for l in body.splitlines() if l.strip().startswith(b'discount_condlist'))
        compact=b''.join(line.split(b'=',1)[1].split());stamp=14695981039346656037
        for c in compact:stamp=(stamp^c)*1099511628211&((1<<64)-1)
        assert len(compact)==168 and stamp==0x49c4d9229a6b173a
        profile=z.read('configs/gameplay/character_desc_zaton.xml').split(b'id="zat_a2_stalker_mechanic"',1)[1].split(b'</specific_character>',1)[0]
        assert b'<mechanic_mode>1</mechanic_mode>' in profile and b'<community>stalker</community>' in profile
if args.scripts and args.configs:print('PRIVATE_COP_REPAIR_ORACLE_OK: original exact repair callback source, mechanic profile, discount condlist and stock price expression.')

# New provider identity survives both UI confirmation and native settlement.
ordered(rules,'enum class Provider','cardan=1,yar=2,signaller=3','story_free','provider==b.provider&&story_free==b.story_free','q.story_free?(story_provider(q.provider)&&!q.price):q.price!=0','if(earned)return 0.')
ordered(source,'"jup_b19_freedom_yar",Provider::yar','"pri_a22_army_signaller",Provider::signaller','level=="jupiter"||level=="pripyat"','cfg->line_exist(mechanic,"discount_condlist")','n==which.bytes&&digest==which.digest','expected_condlist(vm,config,*q->mechanic)','story.HasInfo("pri_a25_free_repair")')
ordered(reg,'!npc->IsTradeEnabled()','npc->SpecificCharacter().upgrade_mechanic()','stock_repair_native::mechanic_at','OXRMP_SpecificCharacterId()','specific.c_str(),mechanic->section','CharacterInfo().Profile().c_str(),mechanic->section','current_discount(*g_actor,*mechanic)','mechanic->provider','contact->discount,contact->provider','const auto live=remote_repair_offer(r,before,step)')
ordered(codec,'provider_repair?29:repair?28:','service(r.value.repair_quote);service(r.value.native_repair_paid)','read(d,n,29)','(provider_repair?2:0)','q.provider=native_repair::Provider(tag&0x7fu)','!native_repair::story_provider(offered.provider)&&!native_repair::story_provider(paid.provider)')
assert 'q.story_free=(tag&0x80u)!=0' in codec
layout=(args.engine/'src/xrGame/ui/UITalkDialogWnd.cpp').read_text(encoding='utf-8-sig')
assert 'UIToTradeButton.Show(trade_enabled)' in layout and 'if (mechanic_mode)' in layout
if args.configs:
    import re
    with zipfile.ZipFile(args.configs) as z:
        cfg=z.read('configs/misc/stalkers_upgrade_info.ltx')
        for area,key in [('jupiter','jup_b19_freedom_yar'),('pripyat','pri_a22_army_signaller')]:
            k=key.encode('ascii')
            section=cfg.split(b'['+k+b']',1)[1].split(b'\n[',1)[0]
            ls=[l.split(b';',1)[0].strip() for l in section.splitlines() if l.split(b';',1)[0].strip()]
            assert len(ls)==1
            lhs,rhs=ls[0].split(b'=',1);assert lhs.strip()==b'discount_condlist'
            compact=b''.join(rhs.split());stamp=14695981039346656037
            for c in compact:stamp=(stamp^c)*1099511628211&((1<<64)-1)
            assert len(compact)==44 and stamp==0xbec5a6394d4d635a
            assert re.fullmatch(rb'\{\+pri_a25_free_repair\}%=mech_discount\(0\.00\)%',compact)
            spawn=z.read(f'configs/creatures/spawn_sections_{area}.ltx').split(b'['+k+b']:',1)[1].split(b'\n[',1)[0]
            for field in [b'story_id',b'character_profile']:
                assert re.search(rb'^'+field+rb'\s*=\s*'+k+rb'\s*$',spawn,re.M)
            profile=z.read(f'configs/gameplay/character_desc_{area}.xml').split(b'id="'+k+b'"',1)[1].split(b'</specific_character>',1)[0]
            assert b'<mechanic_mode>1</mechanic_mode>' in profile
        assert b'+pri_a25_free_repair' in z.read('configs/misc/tm_pripyat.ltx')
    print('PRIVATE_COP_STORY_REPAIR_ORACLE_OK: two distinct stock registered mechanics, original waiver driven by the host story, genuine vanilla menu gating.')

# Original native upgrade mode shows the equipped stock slots, and repair
# writes just condition. The real target remains exactly in its owner slot.
stock_ui=(args.engine/'src/xrGame/ui/UIActorMenuUpgrade.cpp').read_text(encoding='utf-8-sig')
ordered(stock_ui,'void CUIActorMenu::InitUpgradeMode()', 'InitInventoryContents(m_pLists[eInventoryBagList])')
stock_slots=(args.engine/'src/xrGame/ui/UIActorMenuInventory.cpp').read_text(encoding='utf-8-sig')
ordered(stock_slots,'void CUIActorMenu::InitInventoryContents(', 'if (onlyBagList)', 'InitCellForSlot(INV_SLOT_2)', 'InitCellForSlot(INV_SLOT_3)', 'InitCellForSlot(OUTFIT_SLOT)')
assert 'void SetCondition(float val) { m_fCondition = val; }' in (args.engine/'src/xrGame/inventory_item.h').read_text(encoding='utf-8-sig')
ordered(reg,'remote_repair_offer(Row& r,const personal::State& prior,u64 step)', 'remote_inventory_mutation_ready(r,prior,step)',
    'exact_worn_jacket', 'exact_active_medusa_belt', 'remote_repair_contact(r)', 'ruck->repair_quote')
ordered(reg,'remote_inventory_repair(Row& r', 'participant.actor_->Visual()', 'private_bag_edition(before,exact,owned)',
    'expected_source=*source', 'native_repair::matches', 'expected_source.image.money=', 'gear::journal().begin(role)',
    'bag.repair_passive', 'participant.actor_->Visual()!=visual', 'private_bag_edition(*result.state,exact,owned)',
    'expected_source.same(*unit_proof)', 'custody.note_repair')
ordered(ruck,'repair_quote(const personal::State& prior','layout->held==index','layout->outfit==index',
    'item.CurrPlace()!=(active?eItemPlaceSlot:eItemPlaceRuck)','IsQuestItem()','has_any_upgrades()',
    'repair_passive(const personal::State& prior','bool(jacket->worn_entity_)!=(prior.outfit==from.id)',
    'jacket->wear_capture_ready()','jacket->SetCondition(*wear)')
ordered(guard,'bool(image.outfit)==actual.jacket_active','bool(image.belt)==actual.medusa_belt_active',
    'bool(image.hand)==actual.weapon.hand','native_repair::matches')
print('NATIVE_EQUIPPED_REPAIR_SOURCE_OK: original slots, exact same child/rig/payment and independent OH/OI active gear.')
