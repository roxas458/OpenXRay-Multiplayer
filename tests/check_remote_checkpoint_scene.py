"""Source-only native static map handoff boundary. No build, CI or game."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'
s=(a/'static_surface_native.inc').read_text()
p=(a/'remote_checkpoint_scene_owner.inc').read_text()
i=(a/'remote_checkpoint_import.hpp').read_text()
m=(a/'mounted_content_native.hpp').read_text()
h=(a/'remote_checkpoint_scene_native.hpp').read_text()
def order(body,*nodes):
    start=0
    for node in nodes:
        start=body.index(node,start)+len(node)
assert 'bool queue_remote(std::unique_ptr<Endpoint>,remote_checkpoint::VerifiedImport,mounted_content::Match,bool explicit_intent)' in h
queue=s[s.index('bool queue_remote('):s.index('bool queue(std::unique_ptr<Ticket>')]
order(queue,'!explicit_intent','remote_map_available()','remote_pending||g_pGameLevel','Engine.Event.Peek("KERNEL:start")','RemotePending source','source.current()','source.mounted.current()','source.verified_disk(*checked)','remote_entry::inspect_mounted(source.level())','remote_pending.emplace','Engine.Event.Defer("KERNEL:start",0,u64(xr_strdup(remote_route)))')
start=s[s.index('bool start(CLevel& level'):s.index('const bool private_route=client')]
order(start,'const bool remote=client','if(remote||remote_pending)','auto source=std::move(remote_pending);remote_pending.reset();pending.reset();','loading=&level','!server&&remote&&source','cold(level)&&!level.pLevel','source->frontend.start(&level,true,true)==guest_frontend::Start::restricted','source->current()','source->verified_disk(*before)','source->mounted.current_serverless(&level)','mounted_index(source->level())','acquire_static(level,u32(id))','source->map_current(level)','level.OXRMP_SetPreparedLevelName','source->mounted.current_serverless(&level)','remote_scene=std::make_unique<RemoteScene>','remote_scene->open()','request_disconnect(true);return true;')
assert 'if(static_surface::remote_pending)return static_surface::remote_pending->frontend.claim(level);' in s
assert 'if(remote_pending)return false;' in s
assert 'remote_scene.reset();' in s[s.index('void cleanup(CLevel* level)'):]
order(p,'constexpr char remote_route[]="oxrmp-remote-verified-map-v1"','std::unique_ptr<Endpoint> socket','remote_checkpoint::VerifiedImport imported','mounted_content::Match mounted','guest_frontend::Reservation frontend{true}','const std::thread::id thread','if(!owner()||!socket)return false;','checkpoint_transfer_selection()','!socket->id()&&!socket->is_ready()','imported.receipt_current(done)','mounted.witness().digest==imported.content_digest()','socket->poll()','socket->received_checkpoint_transfer()','imported.isolated_from(saves())','imported.current(done,witness)','imported.isolated_from(saves())','bool map_current','!level.OXRMP_PreparedGuestFrontend()||!cold(level)','GetStaticModel()->get_tris_count()','remote_entry::same_component(folder,this->level())','bool installed_map','actual=level.name()','map_current(level)&&actual.c_str()')
assert 'bool isolated_from(const fs::path& stock_saves)' in i and 'stock_saves==stock_saves_' in i
assert 'io::separate(cache_root_,stock_saves)&&io::separate(directory_,stock_saves)' in i
order(m,'collect(std::string_view target,const IGame_Level* expected,bool serverless=false)','if(serverless&&(!expected||(g_ai_space&&ai().get_alife())))return {};','if(expected&&!serverless)','get_spawn_name().c_str()','capture_serverless','current_serverless','!expected||source_.loaded','detail::capture_serverless','!actual->loaded&&detail::same(source_,*actual)')
order(p,'class RemoteScene final','lifetime::Owner install_','bool open()','source_.installed_map(level_)','source_.mounted.current_serverless(&level_)','renderer_.acquire_remote_map()','renderer_.camera_ready(false)','ResourcesDeferredUpload()','source_.current()','source_.verified_disk(*done)','source_.installed_map(level_)','source_.mounted.current_serverless(&level_)','prepare_checkpoint_native_guest(*done,install_.mark(),true)','requested_=true','Device.seqFrame.Add','IR_Capture()','ShowLoadingScreen(false)')
order(p,'void OnFrame()','source_.current()','!install_.mark().alive()','source_.installed_map(level_)','!renderer_.live()','checkpoint_native_guest_receipt()','approved->side()!=checkpoint_transfer::NativeSide::guest','!approved->live()','install_.mark().same(approved->install_lifetime())','bootstrap::same(approved->offer(),source_.imported.offer())','approved->content_digest()!=source_.imported.content_digest()','source_.verified_disk(*done)','source_.mounted.current_serverless(&level_)','accepted_=true')
order(p,'void clear()','install_.retire()','Device.seqFrame.Remove','IR_Release()','source_.socket.reset()','renderer_.finish_render()','renderer_.clear()')
# No peer-supplied path, stock loader, stock send/control, stock simulation or
# ordinary observer/native Ready becomes available through this route.
for forbidden in ['CALifeStorageManager::','load_game(','Game:QuickLoad','FS.r_open(', 'M_CLIENTREADY', 'request_observer_control(', 'request_native_guest_role(', 'native_guest_motion', 'net_Load(', 'net_Start(', 'Server->']:
    assert forbidden not in p,forbidden
assert 'remote_checkpoint_scene_native.hpp' in (r/'tools/patch_openxray.py').read_text()
print('REMOTE_CHECKPOINT_SCENE_SOURCE_OK actual single-use cold native map lifecycle, exact mounted/disk/scene/link proof, no peer stock save or gameplay Ready')
