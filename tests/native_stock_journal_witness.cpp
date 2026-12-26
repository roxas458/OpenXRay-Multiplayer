// Linux-linkable stock xrGame types (not exported by retail Windows DLL).
// Real CGameTaskRegistry, CGameTask/SGameTaskKey serializers and CMemoryWriter.
// Synthetic task and spawn packets; no Lua, retail saves, AI or guest loading.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "xrCore/Compression/rt_compressor.h"
#include "xrServerEntities/alife_space.h"
#include "xrScriptEngine/xrScriptEngine.hpp"
#include "xrScriptEngine/ScriptExporter.hpp"
#include "xrGame/GameTask.h"
#include "save_world_witness.hpp"
#include "saved_registry_fixture.hpp"
#include <cstdio>
namespace sw=oxrmp::save_world_witness;
using namespace oxrmp;
int main(){
    Memory._initialize();rtc_initialize();
    struct Cleanup{~Cleanup(){for(auto& x:g_active_task_id)x=nullptr;Memory._destroy();}} cleanup;
    CGameTaskRegistry registry;
    auto* task=xr_new<CGameTask>();task->m_ID="st_test_stock";task->m_ReceiveTime=9180;task->m_Title="witness-A";
    task->m_icon_rect.set(0,0,1,1);
    vGameTasks rows;rows.emplace_back(task->m_ID);rows.back().game_task=task;registry.add(0,rows);
    g_active_task_id[0]=task->m_ID;
    sw::Scope scope{{{1,2},{3,4}},12,77,0,{1,22}};
    const party_profile::Guid campaign{181,611};
    sw::Ledger ledger;std::uint32_t gen=0;
    auto capture=[&]() -> std::optional<sw::Proof> {
        CMemoryWriter w;IWriter& sink=w;sw::Writer pass(&sink,scope);
        SavedRegistryFixtureRow actor{0,UINT16_MAX,12,"actor",{}};SavedRegistryFixture rows{{0,&actor}};
        if(!pass.registry_begin(&sink,rows))return {};
        observe_stock_fixture(pass,&sink,rows);
        w.open_chunk(ALIFE_CHUNK_DATA);w.w_u32(ALIFE_VERSION);w.close_chunk();
        w.open_chunk(GAME_TIME_CHUNK_DATA);w.w_u64(113);w.w_float(12.f);w.w_float(12.f);w.close_chunk();
        w.open_chunk(SPAWN_CHUNK_DATA);w.open_chunk(0);w.w_stringZ("all");w.w(scope.world.spawn.data(),16);
        w.close_chunk();w.open_chunk(1);w.w_u32(0);w.close_chunk();w.close_chunk();
        w.open_chunk(OBJECT_CHUNK_DATA);w.w_u32(1);
        CMemoryWriter spawn;spawn.w_u16(1);spawn.w_stringZ("actor");spawn.w_stringZ("actor");
        for(unsigned i=0;i<28;++i)spawn.w_u8(0);
        spawn.w_u16(0);spawn.w_u16(65535);spawn.w_u16(65535);spawn.w_u16(33);
        spawn.w_u16(128);spawn.w_u16(1);spawn.w_u16(1);spawn.w_u16(0);spawn.w_u16(12);spawn.w_u16(3);spawn.w_u8(77);
        w.w_u16(u16(spawn.size()));w.w(spawn.pointer(),spawn.size());w.w_u16(2);w.w_u16(0);w.close_chunk();
        w.open_chunk(REGISTRY_CHUNK_DATA);
        w.w_u64(0xfde);
        const auto start=w.tell();
        sw::write_journal(registry,sink,[&]{registry.save(sink);});
        const auto end=w.tell();
        w.w_u64(0xede);w.close_chunk();
        auto tag=dropin_lineage::encode(campaign);w.w_chunk(dropin_lineage::tag,tag.data(),tag.size());
        if(!pass.registry_end(&sink,rows))return {};
        const auto facts=host_save_baseline::inspect(w.pointer(),w.size());
        if(!facts||facts->spawn!=scope.world.spawn||facts->lineage!=campaign)return {};
        auto f=pass.freeze(w.pointer(),w.size(),facts->objects,facts->game_time);
        if(!f||f->journal.owners!=1||f->journal.tasks!=1||f->journal.bytes!=end-start||
            f->journal.digest!=checkpoint_file::fingerprint(w.pointer()+start,end-start))return {};
        const u32 n=static_cast<u32>(w.size());
        std::vector<std::uint8_t> compressed(rtc_csize(n));
        const auto written=rtc_compress(compressed.data(),static_cast<u32>(compressed.size()),w.pointer(),n);
        if(!written||written>compressed.size())return {};
        const checkpoint_file::Header hd{UINT32_MAX,ALIFE_VERSION,n};
        const auto exact=party_disk::capture(hd.data(),compressed.data(),written);if(!exact)return {};
        host_save_baseline::Stage host;
        const host_save_baseline::Context ctx{scope.world,scope.epoch,scope.level};
        if(!host.remember(ctx,++gen,*facts,exact))return {};
        std::optional<sw::Proof> proof;
        host.publish_local(ctx,[&](const auto& m,const auto& verified){
            if(verified!=exact)return false;
            proof=ledger.seal(f,scope,campaign,{m.epoch,m.level,m.receipt,m.byte_count,m.generation},m.objects);
            return bool(proof);
        });return proof;
    };
    const auto a=capture(),b=capture();if(!a||!b||a->base.receipt!=b->base.receipt||a->journal_revision!=1||b->journal_revision!=1)return 1;
    task->m_Title="witness-B";
    auto c=capture();if(!c||a->base.receipt==c->base.receipt||a->data->journal.digest==c->data->journal.digest||c->journal_revision!=2)return 2;
    g_active_task_id[0]=nullptr;const auto d=capture();if(!d||d->base.receipt==c->base.receipt||d->data->journal.digest==c->data->journal.digest||d->journal_revision!=3)return 3;
    std::puts("actual CoP CGameTaskRegistry::save/CGameTask::save: actual RTC receipt, writer-bound task & active selection revisions; no gameplay");
}
