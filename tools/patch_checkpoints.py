"""Transactional, checked edits only against the pinned engine tree."""
def checkpoint_edits(engine):
    root=engine/'src/xrGame'
    files={}
    def change(path,old,new):
        f=root/path; data=files.get(f,f.read_bytes())
        nl=b'\r\n' if b'\r\n' in data else b'\n'
        a=old.encode().replace(b'\n',nl);b=new.encode().replace(b'\n',nl)
        if data.count(a)!=1: raise ValueError(f"{path}: unexpected checkpoint context: {old[:70]}")
        files[f]=data.replace(a,b,1)
    h='alife_storage_manager.h'; c='alife_storage_manager.cpp'; u='alife_update_manager.cpp'
    change(h,'    void prepare_objects_for_save();','    bool oxrmp_write(LPCSTR name, bool update, bool verify, bool exclusive);\n    void prepare_objects_for_save();')
    change(h,'    void save(NET_Packet& net_packet);','    void save(NET_Packet& net_packet);\n    bool oxrmp_checkpoint(LPCSTR slot, bool prepare);')
    change(c,'#include "autosave_manager.h"','#include "autosave_manager.h"\n#include "checkpoint_hooks.hpp"\n#include "checkpoint_file.hpp"\n#include "stock_save_file.hpp"\n#include "party_rollback_hooks.hpp"\n#include "private_route_hooks.hpp"\n#include "arrival_writer_hooks.hpp"\n#include "handoff_save_chunks.hpp"')
    change(c,'void CALifeStorageManager::save(LPCSTR save_name_no_check, bool update_name)\n{','''void CALifeStorageManager::save(LPCSTR name, bool update)
{
    oxrmp_write(name,update,false,false);
}
bool CALifeStorageManager::oxrmp_checkpoint(LPCSTR slot,bool prepare)
{
    if (oxrmp::party_rollback::native_write_blocked()) return false;
    if (!slot || !oxrmp::checkpoint_file::valid_slot(slot)) return false;
    string_path previousLast; xr_strcpy(previousLast,g_last_saved_game);
    if (prepare) prepare_objects_for_save();
    const bool ok=oxrmp_write(slot,false,true,true);
    xr_strcpy(g_last_saved_game,previousLast);
    return ok;
}
bool CALifeStorageManager::oxrmp_write(LPCSTR save_name_no_check, bool update_name, bool verify, bool exclusive)
{
    if (oxrmp::party_rollback::native_write_blocked()) return false;
    // Only the owner-frame, exact post-load receipt may turn this one
    // exclusive write into a fresh shared baseline. No network slot name.
    const bool rejoin=exclusive && verify && oxrmp::party_rollback::enter_rejoin_writer(save_name_no_check);
    if (exclusive && save_name_no_check && (!std::strncmp(save_name_no_check,"oxrmp_cp_153_",13)||
        !std::strncmp(save_name_no_check,"oxrmp_cp_154_",13)) && !rejoin) return false;''')
    change(c,'    xr_strcpy(g_last_saved_game, save_name);\n\n    string_path saveBackup;', '    if (exclusive && xr_strcmp(save_name,save_name_no_check)) return false;\n    string_path oxrmp_prior_last; xr_strcpy(oxrmp_prior_last,g_last_saved_game);\n    xr_strcpy(g_last_saved_game, save_name);\n\n    string_path saveBackup;')
    change(c,'            Log("There is no file name specified!");\n            return;', '            Log("There is no file name specified!");\n            return false;')
    change(c,'''    string_path oxrmp_prior_last; xr_strcpy(oxrmp_prior_last,g_last_saved_game);
    xr_strcpy(g_last_saved_game, save_name);

    string_path saveBackup;
    xr_strcpy(saveBackup, m_save_name);''','''    string_path oxrmp_prior_last; xr_strcpy(oxrmp_prior_last,g_last_saved_game);
    xr_strcpy(g_last_saved_game, save_name);

    string_path saveBackup;
    xr_strcpy(saveBackup, m_save_name);
    // Any failed verified writer (including update=true and early script or
    // lineage refusal) must keep the actual previous stock Continue target.
    struct VerifiedSaveNames
    {
        string_path& name; string_path& last;
        const string_path& old_name; const string_path& old_last;
        bool guarded; bool committed=false;
        ~VerifiedSaveNames(){ if(guarded&&!committed){xr_strcpy(name,old_name);xr_strcpy(last,old_last);} }
    } oxrmp_names{m_save_name,g_last_saved_game,saveBackup,oxrmp_prior_last,verify};''')
    change(c,'    u32 source_count;', '''    static_assert(ALIFE_VERSION == 7 && ALIFE_CHUNK_DATA == 0 && SPAWN_CHUNK_DATA == 1 &&
        OBJECT_CHUNK_DATA == 2 && GAME_TIME_CHUNK_DATA == 5 && REGISTRY_CHUNK_DATA == 9,
        "Re-audit the host baseline layout before changing the pinned CoP serializer");
    std::optional<oxrmp::host_save_baseline::SourceFacts> baselineFacts;
    u32 source_count;''')
    change(c,'        void* source_data = stream.pointer();','''        void* source_data = stream.pointer();
        if (verify && (!exclusive || rejoin) && oxrmp::party_rollback::watch_host_baseline())
            baselineFacts=oxrmp::host_save_baseline::inspect(source_data,source_count);''')
    change(c,'        registry().save(stream);','''        registry().save(stream);
        oxrmp::handoff_runtime::save_chunk(stream);
        // Stock IWriter::w_chunk takes void* even for its uncompressed
        // read-only branch. Use that same open/write/close sequence with
        // the immutable metadata buffers and prove none requires compression.
        static_assert(((oxrmp::dropin_lineage::tag | oxrmp::party_rollback::late_writer_chunk |
            oxrmp::party_rollback::packet_writer_chunk | oxrmp::managed_guest_attribution::chunk_tag) & CFS_CompressMark) == 0,
            "OXRMP save metadata must remain uncompressed native chunks");
        const auto writeOXRMPChunk=[&stream](u32 tag,const void* bytes,size_t size)
        {
            stream.open_chunk(tag);
            stream.w(bytes,size);
            stream.close_chunk();
        };
        const bool firstHost=exclusive && rejoin && oxrmp::party_rollback::first_host_writer_entered();
        const auto lineage=oxrmp::party_rollback::local_lineage_for_write(verify && (!exclusive || firstHost));
        if (!lineage && (firstHost || oxrmp::party_rollback::preserve_marked_lineage()))
        {
            Msg("! OXRMP: marked campaign cannot lose its native save lineage");
            xr_strcpy(m_save_name, saveBackup);
            xr_strcpy(g_last_saved_game, oxrmp_prior_last);
            return false;
        }
        if (lineage) writeOXRMPChunk(oxrmp::dropin_lineage::tag,lineage->data(),lineage->size());
        if (const auto late=oxrmp::party_rollback::late_writer_marker())
            writeOXRMPChunk(oxrmp::party_rollback::late_writer_chunk,late->data(),late->size());
        if (const auto edition=oxrmp::party_rollback::packet_writer_marker())
            writeOXRMPChunk(oxrmp::party_rollback::packet_writer_chunk,edition->data(),edition->size());
        const auto attribution=oxrmp::party_rollback::managed_attribution_for_write(lineage);
        if (!attribution)
        {
            Msg("! OXRMP: native attribution history not verified; no shared save written");
            xr_strcpy(m_save_name, saveBackup);
            xr_strcpy(g_last_saved_game, oxrmp_prior_last);
            return false;
        }
        if (!attribution->empty())
            writeOXRMPChunk(oxrmp::managed_guest_attribution::chunk_tag,attribution->data(),attribution->size());''')
    change(c,'    IWriter* writer = FS.w_open(temp);','''    oxrmp::checkpoint_file::Header headerBytes{u32(-1),ALIFE_VERSION,source_count};
    bool published=false;
    if (exclusive)
    {
        string_path normalized; xr_strcpy(normalized,temp); convert_path_separators(normalized);
        const auto directory=oxrmp::checkpoint_file::engine_path(normalized).parent_path();
        published=oxrmp::checkpoint_file::publish(directory,save_name,headerBytes,dest_data,dest_count);
        if (published) FS.rescan_path(game_saves_path,false);
    }
    else if (verify && oxrmp::party_rollback::menu_host_package_requested() && !oxrmp::dropin_local::opt_in())
    {
        // Actual stock VFS path (including localized basename). No direct
        // truncation before verification and no intermediate published save.
        string_path normalized; xr_strcpy(normalized,temp); convert_path_separators(normalized);
        published=oxrmp::stock_save_file::publish(oxrmp::checkpoint_file::engine_path(normalized),headerBytes,dest_data,dest_count);
        if (published) FS.rescan_path(game_saves_path,false);
    }
    else
    {
    IWriter* writer = FS.w_open(temp);''')
    change(c,'            xr_strcpy(m_save_name, saveBackup);\n        return;','            xr_strcpy(m_save_name, saveBackup);\n        return false;')
    change(c,'    xr_free(dest_data);\n    FS.w_close(writer);','''    FS.w_close(writer);
    published=true;
    if (verify)
    {
        string_path normalized; xr_strcpy(normalized,temp); convert_path_separators(normalized);
        try { published=oxrmp::checkpoint_file::verify(oxrmp::checkpoint_file::engine_path(normalized),headerBytes,dest_data,dest_count); }
        catch (...) { published=false; }
    }
    }
    if (published && verify)
        oxrmp::party_rollback::saved_bytes(save_name,exclusive && !rejoin,headerBytes.data(),dest_data,dest_count,baselineFacts);
    if (published && verify && exclusive && !rejoin)
        oxrmp::checkpoints::arrival_writer_saved(save_name,headerBytes.data(),dest_data,dest_count);
    if (published && verify && oxrmp::handoff_runtime::audit_enabled())
    {
        auto id=oxrmp::checkpoint_file::fingerprint(headerBytes.data(),sizeof(headerBytes));
        oxrmp::handoff_runtime::checkpoint_saved(oxrmp::checkpoint_file::fingerprint(dest_data,dest_count,id));
    }
    xr_free(dest_data);
    if (!published)
    {
        Msg("! OXRMP save verification failed: %s",temp);
        if (!update_name) xr_strcpy(m_save_name, saveBackup);
        return false;
    }''')
    change(c,'    if (!update_name)\n        xr_strcpy(m_save_name, saveBackup);\n}', '    if (!update_name)\n        xr_strcpy(m_save_name, saveBackup);\n    oxrmp_names.committed=true;\n    return true;\n}')
    # Tagged QuickLoad and the one exact accepted private arrival each use
    # their own verified immutable stock reader. The arrival is NOT tagged
    # rollback. Unrelated ordinary loads still use the original locator.
    change(c,'    IReader* stream = FS.r_open(file_name);','''    const bool arrival_required=oxrmp::private_route_native::requires_arrival_pin(save_name);
    const auto party_image = oxrmp::party_rollback::loading(save_name);
    const auto arrival_image=arrival_required&&!party_image?oxrmp::private_route_native::loading_image(save_name):oxrmp::party_disk::Pinned{};
    if (arrival_required&&(!arrival_image||party_image))
    {
        Msg("! OXRMP: expected private arrival could not borrow its exact native image");
        xr_strcpy(m_save_name, saveBackup);
        return false;
    }
    if (oxrmp::party_rollback::host_pinned_required() && !party_image)
    {
        Msg("! OXRMP: host-only recovery refused an unpinned native load");
        return false;
    }
    const auto stock_image=party_image?party_image:arrival_image;
    IReader party_reader(stock_image ? const_cast<std::uint8_t*>(stock_image->bytes.data()) : nullptr,
        stock_image ? stock_image->bytes.size() : 0);
    IReader* stream = stock_image ? &party_reader : FS.r_open(file_name);''')
    change(c,'    FS.r_close(stream);\n    load(source_data', '    if (!stock_image) FS.r_close(stream);\n    load(source_data')
    change(c,'    VERIFY(graph().actor());','    VERIFY(graph().actor());\n    oxrmp::party_rollback::loaded(save_name,party_image,party_recovery_match);')
    change(c,'    registry().load(source);','''    registry().load(source);
    oxrmp::handoff_runtime::load_chunk(source);
    oxrmp::party_rollback::local_lineage_loaded(source.begin(),source.length());''')
    change(c,'    unload();\n    reload(m_section);','''    const bool party_recovery_match=oxrmp::party_rollback::recovery_image(save_name,stream->begin(),stream->length(),bool(party_image));
    if (!oxrmp::party_rollback::host_pinned_load_input_ok())
    {
        Msg("! OXRMP: common rollback did not consume its exact pinned image; refusing stock unload");
        xr_strcpy(m_save_name, saveBackup);
        return false;
    }
    if (arrival_required&&!oxrmp::private_route_native::arrival_input_consumed(save_name))
    {
        Msg("! OXRMP: exact private arrival read was not consumed; refusing stock unload");
        xr_strcpy(m_save_name, saveBackup);
        return false;
    }
    const auto receipt_content=oxrmp::handoff_runtime::audit_enabled() ?
        oxrmp::checkpoint_file::fingerprint(stream->begin(),stream->length()) : 0;
    unload();
    reload(m_section);''')
    change(c,'    groups().on_after_game_load();','    groups().on_after_game_load();\n    if(receipt_content) oxrmp::handoff_runtime::checkpoint_loaded(receipt_content);')
    change(c,'void CALifeStorageManager::save(NET_Packet& net_packet)\n{','void CALifeStorageManager::save(NET_Packet& net_packet)\n{\n    if (oxrmp::party_rollback::native_write_blocked()) return;')
    change(c,'    save(game_name.c_str(), !!net_packet.r_u8());','''    const bool update=!!net_packet.r_u8();
    if (oxrmp::checkpoints::watch_save())
    {
        oxrmp::party_rollback::host_save_started();
        if (oxrmp_write(game_name.c_str(),update,true,false)) oxrmp::checkpoints::host_saved();
        else oxrmp::party_rollback::host_save_failed();
    }
    else save(game_name.c_str(),update);''')
    change('game_sv_single.cpp','#include "game_sv_single.h"','#include "game_sv_single.h"\n#include "checkpoint_hooks.hpp"\n#include "party_rollback_hooks.hpp"')
    change('game_sv_single.cpp','    alife().save(net_packet);','''    if (!oxrmp::party_rollback::begin_remote_stock_save(net_packet,sender.value())) return;
    struct OXRMPStockSaveRequest { NET_Packet& packet; ~OXRMPStockSaveRequest(){ oxrmp::party_rollback::end_remote_stock_save(packet); } } oxrmp_stock_save{net_packet};
    alife().save(net_packet);''')
    change('game_sv_single.cpp','    return (alife().load_game(game_name.c_str(), true));','''    if (!oxrmp::party_rollback::manual_remote_load_stock_allowed(game_name.c_str(),sender.value())) return false;
    const bool loaded=alife().load_game(game_name.c_str(), true);
    if (loaded) oxrmp::party_rollback::manual_cross_load_accepted(game_name.c_str(),sender.value());
    return loaded;''')
    # Direct-single Level::Send synchronously invokes the local stock server.
    # That exact call must acknowledge the ordinary console load request tag.
    change('console_commands.cpp','        StaticDrawableWrapper* _s = CurrentGameUI()->AddCustomStatic("game_saved", true, compat ? 3.0f : -1.0f);','        if (!oxrmp::party_rollback::stock_save_feedback(S)) return;\n        StaticDrawableWrapper* _s = CurrentGameUI()->AddCustomStatic("game_saved", true, compat ? 3.0f : -1.0f);')
    change('console_commands.cpp','#include "saved_game_wrapper.h"','#include "saved_game_wrapper.h"\n#include "party_rollback_hooks.hpp"')
    change('console_commands.cpp','''        NET_Packet net_packet;
        net_packet.w_begin(M_LOAD_GAME);
        net_packet.w_stringZ(saved_game);
        Level().Send(net_packet, net_flags(TRUE));''','''        if (oxrmp::party_rollback::manual_remote_load_requested(saved_game)) return;
        const auto oxrmp_cross_request=oxrmp::party_rollback::manual_cross_load_requested(saved_game);
        NET_Packet net_packet;
        net_packet.w_begin(M_LOAD_GAME);
        net_packet.w_stringZ(saved_game);
        Level().Send(net_packet, net_flags(TRUE));
        oxrmp::party_rollback::manual_cross_load_dispatched(oxrmp_cross_request);''')
    change('game_sv_single.cpp','    if (ai().get_alife())\n        return (alife().change_level(net_packet));\n    else\n        return (true);','''    if (!ai().get_alife())
        return !oxrmp::checkpoints::requires_shared_world();
    if (!oxrmp::party_rollback::stock_party_route_sender(sender.value())) return false;
    if (oxrmp::checkpoints::gate_exit(net_packet)) return false;
    const bool ok=alife().change_level(net_packet);
    oxrmp::checkpoints::travel_outcome(ok);
    return ok;''')
    change(u,'#include "alife_update_manager.h"','#include "alife_update_manager.h"\n#include "checkpoint_hooks.hpp"\n#include "private_route_hooks.hpp"\n#include "arrival_writer_hooks.hpp"\n#include "party_rollback_hooks.hpp"')
    # The stock load(false) branch otherwise may create a NEW game. An
    # already accepted private arrival may never fall back that way.
    change(u,'    if (new_only || !CALifeStorageManager::load(game_name))\n    {','''    const bool oxrmp_arrival_required=!new_only&&oxrmp::private_route_native::requires_arrival_pin(game_name);
    const bool oxrmp_pinned_required=oxrmp::party_rollback::host_pinned_required();
    if (!oxrmp::party_rollback::manual_remote_load_native_allowed()) return;
    if (new_only || !CALifeStorageManager::load(game_name))
    {
        if (oxrmp_pinned_required)
        {
            R_ASSERT2(false, "OXRMP common checkpoint load not verified; no new-game fallback");
            return;
        }
        if (oxrmp_arrival_required)
        {
            oxrmp::private_route_native::abandon_arrival_input();
            R_ASSERT2(false, "OXRMP private arrival not verified; load the previous common checkpoint");
            return;
        }
        if (!new_only && oxrmp::party_rollback::reject_native_continue_fallback())
        {
            R_ASSERT2(false, "OXRMP selected common save could not be loaded; no new-game fallback");
            return;
        }''')
    change(u,'        new_game(game_name);','        if (!new_only) oxrmp::party_rollback::reject_native_create_fallback();\n        new_game(game_name);')
    # Same-reader reconnect is not legal while the original stock simulator
    # already owns a departure, even if the current request is rejected
    # before the adapter's own route-entry flag. Read-only stock witness.
    change('alife_update_manager.h','    bool change_level(NET_Packet& net_packet);',
        '    bool change_level(NET_Packet& net_packet);\n    bool OXRMP_ChangingLevel() const noexcept { return m_changing_level; }')
    route_entry='bool CALifeUpdateManager::change_level(NET_Packet& net_packet)\n{\n    if (m_changing_level)\n        return (false);'
    change(u,route_entry,route_entry+'\n    if (!oxrmp::checkpoints::begin_native_route(net_packet)) return false;')
    change(u,'        funct(&net_packet);','        funct(&net_packet);\n    if (!oxrmp::checkpoints::confirmed_route(net_packet)) return false;\n    if (!oxrmp::checkpoints::after_native_route_callback()) return false;')
    change(u,'    strconcat(sizeof(autoave_name), autoave_name, Core.UserName, " - ", "autosave");','''    const char* coop_slot=oxrmp::checkpoints::travel_slot();
    if (coop_slot) xr_strcpy(autoave_name,coop_slot);
    else strconcat(sizeof(autoave_name), autoave_name, Core.UserName, " - ", "autosave");''')
    change(u,'    *m_server_command_line = strconcat(sizeof(temp), temp, autoave_name, temp0);\n\n    save(autoave_name);','''    const auto old_options=*m_server_command_line;
    *m_server_command_line = strconcat(sizeof(temp), temp, autoave_name, temp0);
    if (coop_slot) oxrmp::checkpoints::begin_arrival_witness(autoave_name);
    const bool coop_saved=coop_slot ? oxrmp_checkpoint(autoave_name,false) : true;
    // Still holding the actual story CSE at the temporary destination before
    // its original source fields are restored. Only an explicitly frozen
    // private group can veto this otherwise verified stock route.
    const bool private_arrival_ok=!coop_slot || oxrmp::checkpoints::finish_arrival_witness(coop_saved);
    if (!coop_slot) save(autoave_name);''')
    change(u,'    return (true);\n}\n\n#include "xrEngine/IGame_Persistent.h"','''    if (!coop_saved || !private_arrival_ok)
    {
        *m_server_command_line=old_options;
        m_changing_level=false;
        return false;
    }
    return (true);
}

#include "xrEngine/IGame_Persistent.h"''')
    m='Level_network_messages.cpp'
    change(m,'#include "Level.h"', '#include "Level.h"\n#include "checkpoint_hooks.hpp"\n#include "party_rollback_hooks.hpp"')
    change(m,'            if (m_type == M_LOAD_GAME)\n            {',
        '            if (m_type == M_RELOAD_GAME && oxrmp::party_rollback::manual_remote_load_server_blocked()) break;\n            if (m_type == M_LOAD_GAME)\n            {')
    change(m,'                P->r_stringZ_s(saved_name);','''                P->r_stringZ_s(saved_name);
                if (oxrmp::party_rollback::manual_remote_load_ignore_cancelled_reply(saved_name)) break;
                if (oxrmp::party_rollback::manual_remote_load_server_blocked() &&
                    !oxrmp::party_rollback::manual_remote_load_client_expected(saved_name)) break;''')
    change(m,'                        Engine.Event.Defer("Game:QuickLoad", size_t(xr_strdup(saved_name)), 0);',
        '                        if (oxrmp::party_rollback::manual_remote_load_server_blocked()) break;\n                        oxrmp::party_rollback::manual_cross_load_cancel();\n                        Engine.Event.Defer("Game:QuickLoad", size_t(xr_strdup(saved_name)), 0);')
    # Only the existing stock cross-level M_LOAD_GAME branch can carry a
    # previously dispatched request into the actual MakeReconnect. Match the
    # native server options which its successful server load just selected.
    change(m,'''                        break;
                    }
                }
            }
            MakeReconnect();''','''                        break;
                    }
                    if (oxrmp::party_rollback::manual_remote_load_server_blocked())
                    {
                        if (Engine.Event.Peek("KERNEL:disconnect") ||
                            !oxrmp::party_rollback::manual_remote_load_cross_departing(saved_name,wrapper.level_name(),m_caServerOptions.c_str())) break;
                    }
                    else if (!Engine.Event.Peek("KERNEL:disconnect"))
                        oxrmp::party_rollback::manual_cross_load_departing(saved_name,wrapper.level_name(),m_caServerOptions.c_str());
                    else oxrmp::party_rollback::manual_cross_load_cancel();
                }
            }
            MakeReconnect();''')
    change(m,'void CLevel::ClientReceive()\n{','void CLevel::ClientReceive()\n{\n    if (oxrmp::checkpoints::take_reconnect()) { MakeReconnect(); return; }')
    change(m,'            MakeReconnect();\n        }\n        break;',
              '            if (m_type != M_CHANGE_LEVEL || !oxrmp::checkpoints::hold_reconnect())\n                MakeReconnect();\n        }\n        break;')
    return files
