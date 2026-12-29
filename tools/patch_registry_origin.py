"""Checked read-only provenance hooks; never alter stock object data or simulation."""
def registry_origin_edits(engine,checkpoints):
    root=engine/'src/xrGame'
    files={}
    def change(path,old,new,shared=False):
        f=root/path; dest=checkpoints if shared else files
        data=dest[f] if f in dest else f.read_bytes()
        nl=b'\r\n' if b'\r\n' in data else b'\n'
        src=old.encode().replace(b'\n',nl)
        if data.count(src)!=1:raise ValueError(path+' origin: '+old[:80])
        dest[f]=data.replace(src,new.encode().replace(b'\n',nl),1)
    # Typed observation AFTER the stock UPDATE_Read consumes exactly its subrecord;
    # never forward the NET_Packet, raw bytes or the source pointer.
    u='xrServer_process_update.cpp'
    change(u,'#include "xrServer_Objects.h"','#include "xrServer_Objects.h"\n#include "entity_probe_hooks.hpp"')
    change(u,'CL->ID.value(), P.r_tell(), _pos, E->ID);\n            }',
        'CL->ID.value(), P.r_tell(), _pos, E->ID);\n            }\n            else oxrmp::stock_probe::updated(*this,CL,*E);')
    c='alife_object_registry.cpp'
    change(c,'#include "xrServerEntities/xrMessages.h"','#include "xrServerEntities/xrMessages.h"\n#include "registry_origin_native.inc"')
    change(c,'CALifeObjectRegistry::~CALifeObjectRegistry()\n{','CALifeObjectRegistry::~CALifeObjectRegistry()\n{\n    oxrmp::origin::registry_gone(this);')
    change(c,'    ALife::OBJECT_VECTOR::const_iterator I = object->children.begin();',
      '    oxrmp::origin::detail::row(this,object,object_count,oxrmp::origin::detail::Phase::writer);\n    ALife::OBJECT_VECTOR::const_iterator I = object->children.begin();')
    change(c,'    Msg("* Saving objects...");','    oxrmp::origin::detail::start(this,oxrmp::origin::detail::Phase::writer);\n    Msg("* Saving objects...");')
    change(c,'    Msg("* %d objects are successfully saved", object_count);','    oxrmp::origin::detail::finish(this,object_count,oxrmp::origin::detail::Phase::writer);\n    Msg("* %d objects are successfully saved", object_count);')
    change(c,'    m_objects.clear();','    oxrmp::origin::registry_gone(this);\n    oxrmp::origin::detail::start(this,oxrmp::origin::detail::Phase::import);\n    m_objects.clear();')
    change(c,'        add(*I);','        add(*I);\n        oxrmp::origin::detail::row(this,*I,static_cast<u32>(I-objects+1),oxrmp::origin::detail::Phase::import);')
    change(c,'    Msg("* %d objects are successfully loaded", count);','    oxrmp::origin::detail::finish(this,count,oxrmp::origin::detail::Phase::import);\n    Msg("* %d objects are successfully loaded", count);')
    change('alife_object_registry_inline.h','#pragma once','#pragma once\n#include "registry_origin_lifecycle.hpp"')
    change('alife_object_registry_inline.h','    m_objects.erase(I);','    oxrmp::origin::removed(this,id);\n    m_objects.erase(I);')
    change('alife_switch_manager.cpp','#include "alife_switch_manager.h"','#include "alife_switch_manager.h"\n#include "registry_origin_lifecycle.hpp"')
    change('alife_switch_manager.cpp','    object->m_bOnline = false;', '    oxrmp::origin::scene_gone(object->ID);\n    object->m_bOnline = false;')
    # Native coop NPC proximity; the existing stock simulation and all
    # script/properties gates remain the sole online/offline owner.
    change('alife_update_manager.cpp','#include "alife_update_manager.h"',
        '#include "alife_update_manager.h"\n#include "managed_alife_switch_native.hpp"',True)
    change('alife_update_manager.cpp','    graph().level().update(CSwitchPredicate(this), Device.dwPrecacheFrame > 0);',
        '    oxrmp::managed_alife_proximity::Pass oxrmp_party_switch(oxrmp::managed_alife_proximity::scope(ai().alife()));\n    graph().level().update(CSwitchPredicate(this), Device.dwPrecacheFrame > 0);',True)
    change('alife_dynamic_object.cpp','#include "alife_simulator.h"',
        '#include "alife_simulator.h"\n#include "managed_alife_switch_native.hpp"')
    change('alife_dynamic_object.cpp','if (alife().graph().actor()->o_Position.distance_to(o_Position) > alife().online_distance())',
        'if (alife().graph().actor()->o_Position.distance_to(o_Position) > alife().online_distance() &&\n        !oxrmp::managed_alife_proximity::nearby(*this, alife().online_distance()))')
    change('alife_dynamic_object.cpp','if (alife().graph().actor()->o_Position.distance_to(o_Position) <= alife().offline_distance())',
        'if (alife().graph().actor()->o_Position.distance_to(o_Position) <= alife().offline_distance() ||\n        oxrmp::managed_alife_proximity::nearby(*this, alife().offline_distance(),true))')
    change('alife_online_offline_group.cpp','#include "alife_simulator.h"',
        '#include "alife_simulator.h"\n#include "managed_alife_switch_native.hpp"')
    change('alife_online_offline_group.cpp','if (alife().graph().actor()->o_Position.distance_to((*I).second->o_Position) > alife().online_distance())',
        'if (alife().graph().actor()->o_Position.distance_to((*I).second->o_Position) > alife().online_distance() &&\n            !oxrmp::managed_alife_proximity::nearby(*(*I).second, alife().online_distance()))')
    change('alife_online_offline_group.cpp','if (alife().graph().actor()->o_Position.distance_to((*I).second->o_Position) <= alife().offline_distance())',
        'if (alife().graph().actor()->o_Position.distance_to((*I).second->o_Position) <= alife().offline_distance() ||\n            oxrmp::managed_alife_proximity::nearby(*(*I).second, alife().offline_distance()))')
    change('alife_group_abstract.cpp','#include "alife_simulator.h"',
        '#include "alife_simulator.h"\n#include "managed_alife_switch_native.hpp"')
    change('alife_group_abstract.cpp','I->alife().offline_distance())',
        'I->alife().offline_distance() || oxrmp::managed_alife_proximity::nearby(*tpGroupMember, I->alife().offline_distance()))')
    s='alife_storage_manager.cpp'
    change(s,'#include "party_rollback_hooks.hpp"','#include "party_rollback_hooks.hpp"\n#include "registry_origin_hooks.hpp"',True)
    change(s,'    std::optional<oxrmp::host_save_baseline::SourceFacts> baselineFacts;', '    oxrmp::origin::WriterPass originPass(verify && (!exclusive || rejoin) && oxrmp::party_rollback::watch_host_baseline(), oxrmp::party_rollback::menu_host_package_requested());\n    std::optional<oxrmp::host_save_baseline::SourceFacts> baselineFacts;',True)
    change(s,'    const bool party_recovery_match=', '    oxrmp::origin::load_input(stream->begin(),stream->length());\n    const bool party_recovery_match=',True)
    change(s,'    VERIFY(graph().actor());','    VERIFY(graph().actor());\n    if(graph().actor()) oxrmp::origin::stock_load_completed();',True)
    return files
