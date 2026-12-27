"""Exact native protected stock detector slot, durable identity, real artefact reveal."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
def read(path):return (root/path).read_text(encoding="utf-8")
def stock(path):return (engine/"src/xrGame"/path).read_text(encoding="utf-8",errors="replace")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
ordered(stock("ActorInput.cpp"),"case kDETECTOR:","inventory().ItemFromSlot(DETECTOR_SLOT)","det->ToggleDetector")
ordered(stock("CustomDetector.cpp"),"void CCustomDetector::shedule_Update","Position().set(H_Parent()->Position())","m_artefacts.feel_touch_update(P, m_fAfDetectRadius)",
        "bool CAfList::feel_touch_contact","CDetectList::feel_touch_contact(O)","artefact->GetAfRank() <= m_af_rank","CAfList::scan(",
        "pAf->H_Parent()","detector_position.distance_to(pAf->Position())","pAf->CanBeInvisible() && d < visibility_radius","pAf->SwitchVisibility(true)")
ordered(stock("Artefact.cpp"),"void CArtefact::SwitchVisibility(bool b)","m_detectorObj->SetVisible(b)",
        "void SArtefactDetectorsSupport::SetVisible(bool b)","m_switchVisTime = Device.dwTimeGlobal",
        "m_parent->StartLights()","det_show_particles","StartParticles(","det_show_snd","m_parent->setVisible(b)")
policy=read("adapters/openxray16/pending_inventory_activation.hpp")
ordered(policy,"(state.detector&&state.hand)","matching_detector=!state.detector","item.kind==personal::Kind::echo","echo_recipe::item(item)",
        "matching_detector=matching_detector||item.id==state.detector","matching_hand&&matching_detector")
project=read("adapters/openxray16/managed_echo_active.hpp");ordered(project,"before.hand","echo_recipe::item(*echo)","before.detector!=echo->id","after.detector=equip?echo->id:0")
local=read("adapters/openxray16/managed_stock_echo.hpp")
ordered(local,"bool slot_exact()","CurrSlot()==NO_ACTIVE_SLOT","inv->ItemFromSlot(DETECTOR_SLOT)!=self","CurrSlot()!=DETECTOR_SLOT","load_scan_metadata()",
        'm_artefacts.load(echo_recipe::section,"af"',"},false);","bool set_active(","m_pInventory!=&inv","inv.GetActiveSlot()!=NO_ACTIVE_SLOT",
        "inv.m_ruck.erase","inv.m_slots[DETECTOR_SLOT].m_pIItem=on?self:nullptr","m_bWorking=on","equipped_=on",
        "change(equip)","OXRMP_ClearDetachedMetadata()","change(!equip)","exact(base,row.id)")
assert "m_artefacts.OXRMP_ScanDetached(position,H_Parent(),m_fAfVisRadius,cohort)" in local
assert "return config_.class_id==CLSID_DETECTOR_SIMPLE&&!equipped_&&exact(e,logical)&&model_" in local
patch=read("tools/patch_host_resources.py")
ordered(patch,"bool load_sounds = true","if (load_sounds) HUD_SOUND_ITEM::LoadSound","OXRMP_DetachedConfigured()","OXRMP_ClearDetachedMetadata()",
        "OXRMP_ScanDetached(Fvector","CAfList::OXRMP_ScanDetached(","list.m_ItemInfos.clear()","!feel_touch_contact(a)","m_ItemInfos.try_emplace(a)",
        "curr_ref=&found->second","return scan(position,owner,visibility);")
assert "m_detectorObj->m_parent==this" in patch and "OXRMP_ParticleOwner" in patch
render=read("tools/patch_spectator_render.py")
ordered(render,"oxrmp_detector_particle_v1","expected!=&RImplementation","OXRMP_ResolveDetectorParticle","duration==UINT32_MAX",
        "bool CPSLibrary::OXRMP_ResolveDetectorParticle(","FindPED(name)!=chosen")
scanner=read("adapters/openxray16/managed_echo_scan_native.hpp")
ordered(scanner,"oxrmp_detector_particle_v1","OXRMP_DetectorRevealOwner()","det_show_particles","particles_bone","det_show_snd",
        "stock_sound_value(sound)","particle(effect)","OXRMP_DetectorIdleParticles","Level().ObjectSpace.GetNearest(nearest,position,radius,nullptr)",
        "echo.stock_contact(*a)","props::prove(*host,*a,props::SourceKind::artefact)","CSE_ALifeItemArtefact","cse->m_bALifeControl","cse->m_bOnline",
        "host->sim.objects().object(a->ID(),true)!=cse","a->CanBeInvisible()","reveal_ready(*a)","cohort.size()>=64",
        "echo.active_exact(child,logical)","echo.scan_stock(child,logical,position,cohort)","row.object->getVisible()")
ruck=read("adapters/openxray16/managed_stock_ruck.hpp")
ordered(ruck,"auto* pm=active!=NO_ACTIVE_SLOT","ItemFromSlot(DETECTOR_SLOT)","(pm&&echo)","change_native_echo(","echo->set_active",
        "source_.detector","change_native_echo(unit-units_.begin(),true","s.detector=held.logical",
        "set_carried_echo_active(","echo_active::project","owned(*it->entity","change_native_echo(at,equip","*after==*projected","change_native_echo(at,!equip",
        "visit_active_echo(","before->detector","echo->active_exact","visit(*echo,*entity,logical)","retained.ticket->same(ticket)","*after==*before")
runtime=read("adapters/openxray16/pending_inventory_native.inc")
ordered(runtime,"bind_echo_active(","echo_context(","!world_busy()","echo_available(","echo_active::project",
        "activate_echo(","rl::journal().begin(owner)","apply(exact,*before,equip)","*current==*projected","rl::journal().finish(owner)")
registry=read("adapters/openxray16/managed_medkit_registry.inc")
ordered(registry,"managed_echo_scan(","managed_action_context()","now-r->managed->echo_scan_at<200","verified_managed_motion_scope",
        "acknowledged_motion","complete_supply_scene","state->detector","visit_active_echo","echo_scan::scan","attempted&&!ok",
        "managed_equipment_postcondition_fault","managed_action_frame(","managed_echo_scan(h,lease,binding)")
print("MANAGED_ECHO_ACTIVE_SOURCE_OK real stock detector slot, original class/rank/proximity scan and genuine canonical visibility; no HUD/sonic simulation")
