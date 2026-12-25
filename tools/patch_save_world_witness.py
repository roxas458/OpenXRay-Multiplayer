"""Exact CoP save writer only: no wire, native loading or state mutation."""
def save_world_edits(engine, checkpoints, extras):
    root=engine/'src/xrGame'
    def change(parts,filename,anchor,replacement):
        path=root/filename; data=parts[path] if path in parts else path.read_bytes()
        nl=b'\r\n' if b'\r\n' in data else b'\n'
        src=anchor.encode().replace(b'\n',nl)
        if data.count(src)!=1: raise ValueError('world-witness stock context: '+filename+' '+anchor[:60])
        parts[path]=data.replace(src,replacement.encode().replace(b'\n',nl),1)
    f='alife_storage_manager.cpp'
    a='        CMemoryWriter stream;\n        header().save(stream);'
    change(checkpoints,f,a,'''        CMemoryWriter stream;
        const auto arrivalScope=verify && exclusive && !rejoin ? oxrmp::checkpoints::arrival_writer_scope(save_name) : oxrmp::save_world_witness::Scope{};
        oxrmp::save_world_witness::Writer worldPass(static_cast<IWriter*>(&stream),
            verify && (!exclusive || rejoin) ? oxrmp::party_rollback::host_writer_scope() : arrivalScope);
        header().save(stream);''')
    a='            baselineFacts=oxrmp::host_save_baseline::inspect(source_data,source_count);'
    change(checkpoints,f,a,a+'''
        if(baselineFacts)
            baselineFacts->world_sample=worldPass.freeze(source_data,source_count,baselineFacts->objects,baselineFacts->game_time);
        if(arrivalScope.valid())
        {
            // Actual exclusive writer source before compression, not the live
            // source scene or an old published journal. No extra serialization.
            if(auto arrivalFacts=oxrmp::host_save_baseline::inspect(source_data,source_count))
            {
                arrivalFacts->world_sample=worldPass.freeze(source_data,source_count,arrivalFacts->objects,arrivalFacts->game_time);
                oxrmp::checkpoints::arrival_writer_serialized(save_name,source_data,source_count,*arrivalFacts);
            }
        }''')
    f='alife_registry_container.cpp'
    change(extras,f,'#include "alife_registry_container.h"','#include "alife_registry_container.h"\n#include "save_world_witness.hpp"')
    a='''        if constexpr (isSerializable)
            self->Head::save(writer);'''
    change(extras,f,a,'''        if constexpr (isSerializable && std::is_same_v<Head,CGameTaskRegistry>)
        {
            oxrmp::save_world_witness::write_journal(*static_cast<Head*>(self),writer,
                [&]{self->Head::save(writer);}); // unmodified, exactly once; includes all active IDs
        }
        else if constexpr (isSerializable)
            self->Head::save(writer);''')
