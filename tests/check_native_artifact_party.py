"""Original CoP artifact identity, 150 m ALife keep-online and native pacing."""
from pathlib import Path
import hashlib, re, sys, zipfile
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def read(p):return (root/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for t in tokens:at=s.index(t,at)+len(t)
sys.path.insert(0,str(root/'tools'))
from patch_host_resources import artifact_party_edits
generated=artifact_party_edits(engine,{})
def stock(p):return (engine/'src'/p).read_text(encoding='utf-8-sig')
def overlay(p):return generated[engine/'src'/p].decode('utf-8-sig').replace('\r\n','\n')
art=stock('xrGame/Artefact.cpp');patched=overlay('xrGame/Artefact.cpp')
assert 'Device.vCameraPosition.distance_to(center) - Radius()' in art
assert 'float shedule_Scale() const override;' in overlay('xrGame/Artefact.h')
assert 'managed_artifact_world::schedule_scale(*this,inherited::shedule_Scale())' in patched
ordinary=patched.split('void CArtefact::shedule_Update(u32 dt)',1)[1].split('void CArtefact::create_physic_shell()',1)[0]
assert ordinary==art.split('void CArtefact::shedule_Update(u32 dt)',1)[1].split('void CArtefact::create_physic_shell()',1)[0]
# Preserve the host fast/slow decision, stock 5s reveal timeout, hidden
# patrol force, every stock visibility/timer change and rare original blink.
original=art.split('void SArtefactDetectorsSupport::UpdateOnFrame()',1)[1].split('void SArtefactDetectorsSupport::FollowByPath',1)[0]
adapted=patched.split('void SArtefactDetectorsSupport::UpdateOnFrame()',1)[1].split('void SArtefactDetectorsSupport::FollowByPath',1)[0]
assert adapted.replace(' &&\n            !oxrmp::managed_artifact_world::guest_inside_blink_distance(*m_parent,40.0f)','')==original
ordered(adapted,'m_currPatrolPath','m_parent->m_pPhysicsShell->applyGravityAccel(power)',
        'm_switchVisTime + 5000 < Device.dwTimeGlobal','SetVisible(false)',
        'm_switchVisTime + dwDt < Device.dwTimeGlobal','m_switchVisTime = Device.dwTimeGlobal',
        'm_parent->Position().distance_to(Device.vCameraPosition) > 40.0f','guest_inside_blink_distance','Blink()')
server=stock('xrServerEntities/xrServer_Objects_ALife_Items_script.cpp')
assert 'luabind_class_item1(CSE_ALifeItemArtefact, "cse_alife_item_artefact", CSE_ALifeItem)' in server
assert 'struct CWrapperAbstractItem : public T, public luabind::wrap_base' in stock('xrServerEntities/xrServer_script_macroses.h')
assert 'DEFINE_LUABIND_CLASS_WRAPPER_1(a, CWrapperAbstractItem<a>' in stock('xrServerEntities/xrServer_script_macroses.h')
assert 'class_<CElectricBall, CArtefact>("CElectricBall")' in stock('xrGame/artefact_script.cpp')
assert 'return typeid(entity)==typeid(CWrapperAbstractItem<CSE_ALifeItemArtefact>);' in overlay('xrServerEntities/xrServer_Objects_ALife_Items_script.cpp')
assert 'bool OXRMP_ManagedArtefactScriptWrapper(const CSE_ALifeItemArtefact&) noexcept;' in overlay('xrServerEntities/xrServer_Objects_ALife_Items.h')
for target in ('CMakeLists.txt','xrGame.vcxproj'):
    assert 'xrServer_Objects_ALife_Items_script.cpp' in stock('xrGame/'+target)
exact=read('adapters/openxray16/managed_artifact_stock_native.hpp')
ordered(exact,'cop::Pin retail_artifact_source','native_load_serial()','FS.m_Flags.test(CLocatorAPI::flNeedRescan)',
        'xr_FS.get()','Device.dwFrame','cop_resource("$game_scripts$","se_artefact.script",retail_artifact_source)',
        'entity.m_tClassID!=artifact.GetClassId()','SCRPTART','typeid(entity)==typeid(CSE_ALifeItemArtefact)',
        'typeid(artifact)!=typeid(CElectricBall)','OXRMP_MatchesScriptPair','CElectricBall","se_artefact.se_artefact","artefact_s"',
        'OXRMP_ManagedArtefactScriptWrapper(entity)','retail_source_current()')
scan=read('adapters/openxray16/managed_echo_scan_native.hpp')
ordered(scan,'CSE_ALifeItemArtefact','managed_artifact_stock::entity_matches(*a,*cse)','host->sim.objects().object(a->ID(),true)!=cse',
        'reveal_ready(*a)','const auto reborrow','Level().Objects.net_Find(row.local)','current!=row.object',
        'props::prove(*host,*current','managed_artifact_stock::entity_matches(*current,*cse)',
        'current=reborrow(row)','echo.scan_stock(child,logical,position,cohort)','current=reborrow(row)','current->getVisible()')
live=read('adapters/openxray16/managed_artifact_native.hpp')
ordered(live,'managed_alife_proximity::owner_view','view->fresh(view->scope','artifact.Local()','artifact.H_Parent()',
        'artifact.Center(center)','artifact.Radius()','center.distance_to(view->positions[n])',
        'HostAgentSource::bind','managed_alife_proximity::scope(host->sim)',
        'world_artefact(artifact)','CSE_ALifeItemArtefact','host_world_row',
        'managed_artifact_stock::entity_matches','OXRMP_DetectorRevealOwner','view->era==managed_alife_proximity::era().load',
        'float schedule_scale','bool guest_inside_blink')
assert 'managed_artifact_native.hpp' in read('adapters/openxray16/runtime_impl.hpp')
for forbidden in ('SwitchVisibility(','SetVisible(','CreateHit(','UpdateOnFrame(','AddControlVel(','applyGravityAccel(','o_switch_2_fast('):
    assert forbidden not in live,forbidden
# 150m actual original Lua keep-online is considered only for the existing
# offline distance test. The stock virtual can_switch gate stays before it.
proximity=read('adapters/openxray16/managed_alife_switch_native.hpp')
ordered(proximity,'bool nearby(const CSE_ALifeDynamicObject& row,float limit,bool switching_offline=false)',
        'world_kind(row,availability_active->world_classes)','canonical(row,sim,s)','switching_offline','retail_artifact_keep',
        'SCRPTART','OXRMP_ManagedArtefactScriptWrapper','std::max(limit,150.f)','world_ready(row,sim,world)')
assert 'bool retail_artifact_keep{}' in read('adapters/openxray16/managed_alife_proximity.hpp')
assert 'proximity.retail_artifact_keep=managed_artifact_stock::retail_source_current()' in read('adapters/openxray16/managed_ai_attention_native.hpp')
assert 'nearby(*this, alife().offline_distance(),true)' in read('tools/patch_registry_origin.py')
if len(sys.argv)>2:
    assert len(sys.argv)==4 and sys.argv[2]=='--scripts'
    with zipfile.ZipFile(sys.argv[3]) as z:
        body=z.read('scripts/se_artefact.script');stamp=0xcbf29ce484222325
        for b in body:stamp=((stamp^b)*1099511628211)&((1<<64)-1)
        pin=exact.split('cop::Pin retail_artifact_source{',1)[1].split('};',1)[0]
        size=int(pin.split(',',1)[0]);sha=bytes(int(v,16) for v in re.findall(r'0x([0-9a-f]{2})(?=[,}])',pin))
        assert len(body)==size==1380 and hashlib.sha1(body).digest()==sha
        assert stamp==int(re.search(r'UINT64_C\(0x([0-9a-f]+)\)',pin)[1],16)
        gate=body.decode('cp1251').split('function se_artefact:can_switch_offline ()',1)[1].split('function se_artefact:can_switch_online ()',1)[0]
        ordered(gate,'alife():actor().position:distance_to(self.position) <= 150','return false','return cse_alife_item_artefact.can_switch_offline (self)')
        reg=z.read('scripts/class_registrator.script').decode('cp1251')
        assert re.search(r'cs_register\s*\(object_factory,\s*"CElectricBall",\s*"se_artefact.se_artefact",\s*"SCRPTART",\s*"artefact_s"\)',reg)
# Policy specification, not native runtime. A 150m retail protection never
# enlarges the online admission or a nonretail/stale source.
def distance_limit(base,offline,retail,pin):return max(base,150) if offline and retail and pin else base
assert distance_limit(120,True,True,True)==150
assert distance_limit(180,True,True,True)==180
for offline,retail,pin in ((False,True,True),(True,False,True),(True,True,False)):
    assert distance_limit(120,offline,retail,pin)==120
print('PINNED_ORIGINAL_ARTIFACT_PARTY_SOURCE_OK exact original factory, reveal and 150m offline protection, stock near-body pacing and blink')
