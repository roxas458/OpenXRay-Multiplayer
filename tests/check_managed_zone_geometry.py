#!/usr/bin/env python3
"""Read-only proof of original compound stock CCF shape contact and lifetime."""
from pathlib import Path
import subprocess,sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else r/'engines/openxray16'
assert subprocess.check_output(['git','-C',str(engine),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
def read(path):return (r/path).read_text()
def stock(path):return (engine/'src'/path).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
zone=stock('xrGame/space_restrictor.cpp')
ordered(zone,'bool CSpaceRestrictor::net_Spawn','CSE_ALifeSpaceRestrictor* se_shape','CCF_Shape* shape','SetCForm(shape)',
        'se_shape->shapes.size()','CShapeData::shape_def& S = se_shape->shapes[i]','switch (S.type)',
        'shape->add_sphere(S.data.sphere)','shape->add_box(S.data.box)','shape->ComputeBounds()')
ordered(zone,'bool CSpaceRestrictor::inside(','m_selfbounds.intersect(sphere)','prepared_inside(sphere)',
        'void CSpaceRestrictor::prepare()','shape->shapes.begin()','switch ((*I).type)','m_spheres.push_back(temp)','sphere.mul_43(XFORM(), box)')
assert 'float CSpaceRestrictor::Radius() const { return (GetCForm()->getRadius()); }' in zone
assert 'class CSE_Shape : public IServerEntityShape, public CShapeData' in stock('xrServerEntities/xrServer_Objects.h')
assert 'class CSE_ALifeSpaceRestrictor : public CSE_ALifeDynamicObject, public CSE_Shape' in stock('xrServerEntities/xrServer_Objects_ALife.h')
assert 'class CSE_ALifeCustomZone : public CSE_ALifeSpaceRestrictor' in stock('xrServerEntities/xrServer_Objects_ALife_Monsters.h')
shape=stock('xrEngine/xr_collide_form.cpp')
ordered(shape,'void CCF_Shape::add_sphere','shapes.back().type = 0','shapes.back().data.sphere.set(S)',
        'void CCF_Shape::add_box','shapes.back().type = 1','shapes.back().data.box.set(B)','shapes.back().data.ibox.invert(B)',
        'void CCF_Shape::ComputeBounds','bool bCalcSphere = (shapes.size() > 1)','bv_box.getsphere(bv_sphere.P, bv_sphere.R)',
        'bool CCF_Shape::Contact','for (u32 el = 0; el < shapes.size(); el++)','case 0:',
        'S.intersect(Q)','case 1:','Q.mul_43(XF, T)','P.build(B[0], B[3], B[5])','P.classify(S.P) > S.R')
assert 'custom_zone->inside(sphere)' in stock('xrGame/Actor_Feel.cpp')
assert 'if (!((CCF_Shape*)GetCForm())->Contact(O))' in stock('xrGame/CustomZone.cpp')
radio=stock('xrGame/RadioactiveZone.cpp')
ordered(radio,'float CRadioactiveZone::nearest_shape_radius','Sh->Shapes().size() == 1','return Radius();',
        'CCF_Shape::shape_def& s = Shapes[0];','return s.data.sphere.R;')
geometry=read('adapters/openxray16/managed_zone_geometry.hpp')
ordered(geometry,'max_parts=16','valid_sphere','v[3]>0.f&&v[3]<=1000.f','valid_matrix','m[3]!=0.f',
        'const double det','det/norm>1.e-4','struct Part','kind==b.kind&&values==b.values','struct Geometry','parts==b.parts',
        'g.count>max_parts','g.radius!=g.bounds[3]','if(g.count==1)return g.radius;',
        'if(g.parts[0].kind!=Shape::sphere)return {};','return g.parts[0].values[3];')
closed=read('adapters/openxray16/managed_zone_stock_native.hpp')
ordered(closed,'inline std::optional<managed_zone_geometry::Geometry> geometry(', 'dynamic_cast<CCF_Shape*>(zone.GetCForm())',
        'form->Owner()!=&zone','form->Shapes().size()>geo::max_parts','form->Shapes().size()!=entity.shapes.size()',
        'matrix_value(zone.XFORM())','sphere_value(form->getSphere())','out.radius=zone.Radius()',
        'const auto& local=form->Shapes()[n];const auto& canonical=entity.shapes[n];','local.type!=canonical.type',
        'geo::sphere(sphere_value(local.data.sphere))','geo::sphere(sphere_value(canonical.data.sphere))',
        'geo::box(matrix_value(local.data.box))','geo::box(matrix_value(canonical.data.box))',
        '!(*native==*source)','out.parts[n]=*native','geo::valid(out)','geo::radio_radius(out)',
        'radiation_power(','managed_zone_geometry::radio_radius(exact)','OXRMP_FieldPower(target,*nearest)')
bridge=read('adapters/openxray16/managed_zone_native.hpp')
assert 'using Source=StockSource;' in bridge and 'const auto shape=managed_zone_stock::geometry(zone,*entity)' in bridge
assert 'shape->Shapes().size()!=1' not in bridge
ordered(bridge,'const auto verified=proof(*current_zone,p.source.phase.secondary)','p.source.same(*verified)',
        'current_zone->OXRMP_ManagedTouch','managed_zone_ready','const auto ready_source=proof', 'p.source.same(*ready_source)',
        'radiation_power(*zone,guest,ready_source->shape)','const auto still=proof(*zone,false)','p.source.same(*still)',
        'record_managed_zone(guest,pose,solved.step,++serial,*still')
assert 'record_managed_zone(guest,pose,solved.step,++serial,*still,zone->GetHitType(),u16(0),power,direction,secondary,1)' in bridge
assert 'destroy_revision.load(std::memory_order_relaxed)==revision' in bridge
hooks=read('adapters/openxray16/managed_zone_hooks.hpp')
assert 'std::uintptr_t object{},entity{}' in hooks and 'spawned==b.spawned&&shape==b.shape' in hooks and 'revision==b.revision&&phase==b.phase' in hooks
registry=read('adapters/openxray16/managed_zone_registry.inc')
ordered(registry,'const managed_zone_native::StockSource& expected','zone_owner(target,pose,step,type,field)',
        'stock_revision_current(expected.revision)','Level().Objects.net_Find(expected.id)',
        'reinterpret_cast<std::uintptr_t>(zone)!=expected.object','zone->spawn_time()!=expected.spawned',
        'pulse==expected.phase','reinterpret_cast<std::uintptr_t>(cse)!=expected.entity','host_world_row(',
        'managed_zone_stock::geometry(*zone,*cse)','*geometry==expected.shape','radiation_power(*zone,target,*geometry)',
        'stock_revision_current(expected.revision)','zones.push(hit,step)')
assert 'zone_object.ID()' not in registry and 'GE_HIT' not in registry
assert 'const managed_zone_native::StockSource& zone' in read('adapters/openxray16/native_guest_registry.hpp')
assert 'const managed_zone_native::StockSource& zone' in read('adapters/openxray16/native_guest_host_runtime.hpp')
fixture=read('tests/managed_zone_queue.cpp')
assert all(x in fixture for x in ('geo::radio_radius(compound)==2.f','geo::radio_radius(single)==single.radius','!geo::radio_radius(reversed)',
        '!(moved==compound)','!changed.same_lifetime(original)','changed.same_lifetime(original)&&!changed.same(original)'))
print('MANAGED_NATIVE_COMPOUND_ZONE_SOURCE_OK exact canonical ordered stock sphere/box geometry, original contact and radio radius, numeric incarnation/phase owner recheck')
