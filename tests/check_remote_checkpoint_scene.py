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
assert 'bool queue_remote(std::unique_ptr<Endpoint>,remote_checkpoint::VerifiedImport,mounted_content::Match,' in h
assert 'checkpoint_transfer::LoadReservation,lifetime::Owner reservation_owner,bool explicit_intent)' in h
assert 'OXRMP_CHECKPOINT_NATIVE_LOAD_PRESENT' in h and 'defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)' in s
queue=s[s.index('bool queue_remote('):s.index('bool queue(std::unique_ptr<Ticket>')]
order(queue,'!explicit_intent','remote_map_available()','remote_pending||g_pGameLevel','Engine.Event.Peek("KERNEL:start")','RemotePending source','source.reservation_current()','source.imported.isolated_from(RemotePending::saves())','source.current()','source.imported.receipt_bytes_current(*fresh)','source.reservation_current()','begin_checkpoint_native_load(source.reservation,true)','source.reservation_current()','source.mounted.current()','source.reserved_disk()','remote_entry::inspect_mounted(source.level())','source.reservation_current()','remote_pending.emplace','Engine.Event.Defer("KERNEL:start",0,u64(xr_strdup(remote_route)))')
# Before beginning the held load, no slow image disk pass or mounted VFS
# census may spend the short proof. After begin there's no Endpoint poll.
pre,hold=queue.split('begin_checkpoint_native_load(source.reservation,true)',1)
assert 'source.mounted.current()' not in pre and 'source.reserved_disk()' not in pre
assert 'source.current()' not in hold and 'socket->poll()' not in hold
start=s[s.index('bool start(CLevel& level'):s.index('const bool private_route=client')]
order(start,'const bool remote=client','if(remote||remote_pending)','auto source=std::move(remote_pending);remote_pending.reset();pending.reset();','loading=&level','!server&&remote&&source','cold(level)&&!level.pLevel','source->frontend.start(&level,true,true)==guest_frontend::Start::restricted','source->reservation_current()','source->reserved_disk()','source->mounted.current_serverless(&level)','mounted_index(source->level())','source->reservation_current()','acquire_static(level,u32(id))','source->reservation_current()','source->map_current(level)','level.OXRMP_SetPreparedLevelName','source->mounted.current_serverless(&level)','remote_scene=std::make_unique<RemoteScene>','remote_scene->open()','request_disconnect(true);return true;')
assert 'source->current()' not in start and 'socket->poll()' not in start
assert 'if(static_surface::remote_pending)return static_surface::remote_pending->frontend.claim(level);' in s
assert 'if(remote_pending)return false;' in s
assert 'remote_scene.reset();' in s[s.index('void cleanup(CLevel* level)'):]
order(p,'constexpr char remote_route[]="oxrmp-remote-verified-map-v1"','std::unique_ptr<Endpoint> socket','remote_checkpoint::VerifiedImport imported','mounted_content::Match mounted','checkpoint_transfer::LoadReservation reservation','lifetime::Owner reservation_owner','guest_frontend::Reservation frontend{true}','const std::thread::id thread','if(!owner()||!socket)return false;','checkpoint_transfer_selection()','!socket->id()&&!socket->is_ready()','mounted.witness().digest==imported.content_digest()','imported.receipt_current(done)','reservation.live()','reservation_owner.mark().same(reservation.owner_lifetime())','checkpoint_native_load_reservation()','reservation.same(*live)','reservation.link_lifetime().same(live->link_lifetime())','bootstrap::same(reservation.offer(),imported.offer())','reservation.digest()==imported.digest()','reservation.content_digest()==imported.content_digest()','bool reserved_disk','reservation_current()&&imported.private_source_current(saves())&&reservation_current()','socket->poll()','socket->received_checkpoint_transfer()','bool installed_receipt','imported.receipt_bytes_current(done)','imported.isolated_from(saves())','done.live()','bool map_current','!level.OXRMP_PreparedGuestFrontend()||!cold(level)','GetStaticModel()->get_tris_count()','remote_entry::same_component(folder,this->level())','bool installed_map','actual=level.name()','map_current(level)&&actual.c_str()')
assert 'bool isolated_from(const fs::path& stock_saves)' in i and 'stock_saves==stock_saves_' in i
assert 'io::separate(cache_root_,stock_saves)&&io::separate(directory_,stock_saves)' in i
order(i,'bool receipt_bytes_current','receipt_current(completed)','*completed.image()==image_->bytes','completed.live()','bool private_source_current','isolated_from(stock_saves)','dropin_local::discover(directory_)','detail::exact_image(directory_,manifest_,image_)','isolated_from(stock_saves)')
order(m,'collect(std::string_view target,const IGame_Level* expected,bool serverless=false)','if(serverless&&(!expected||(g_ai_space&&ai().get_alife())))return {};','if(expected&&!serverless)','get_spawn_name().c_str()','capture_serverless','current_serverless','!expected||source_.loaded','detail::capture_serverless','!actual->loaded&&detail::same(source_,*actual)')
opening=p[p.index('    bool open()'):p.index('    void leave()')]
order(opening,'source_.reservation_current()','source_.installed_map(level_)','source_.mounted.current_serverless(&level_)','renderer_.acquire_remote_map()','renderer_.camera_ready(false)','ResourcesDeferredUpload()','source_.reserved_disk()','source_.installed_map(level_)','source_.mounted.current_serverless(&level_)','source_.reservation_current()','resume_checkpoint_native_load(source_.reservation,install_.mark(),true)','resuming_=true','Device.seqFrame.Add','IR_Capture()','ShowLoadingScreen(false)')
for forbidden in ['source_.current()', 'source_.current_receipt()', 'source_.poll_link()', 'socket->poll()', 'prepare_checkpoint_native_guest(']:
    assert forbidden not in opening, forbidden
frame=p[p.index('    void OnFrame()'):p.index('    void OnRender()')]
order(frame,'!resuming_','!install_.mark().alive()','source_.installed_map(level_)','!renderer_.live()','!source_.poll_link()','source_.current_receipt()','if(!requested_)','if(!done){if(!source_.reservation_current())close();return;}','source_.installed_receipt(*done)','source_.installed_map(level_)','prepare_checkpoint_native_guest(*done,install_.mark(),true)','requested_=true','checkpoint_native_guest_receipt()','approved->side()!=checkpoint_transfer::NativeSide::guest','!approved->live()','install_.mark().same(approved->install_lifetime())','bootstrap::same(approved->offer(),source_.imported.offer())','approved->content_digest()!=source_.imported.content_digest()','source_.installed_receipt(*done)','source_.installed_map(level_)','accepted_=true')
# Waiting frames must not reread the entire checkpoint; the readback has
# already happened after actual map/texture install, before fresh challenge.
assert 'reserved_disk()' not in frame and 'private_source_current' not in frame and 'imported.current(' not in frame
order(p,'void clear()','install_.retire()','source_.reservation_owner.retire()','Device.seqFrame.Remove','IR_Release()','source_.socket.reset()','renderer_.finish_render()','renderer_.clear()')
# No peer-supplied path, stock loader, stock send/control, stock simulation or
# ordinary observer/native Ready becomes available through this route.
for forbidden in ['CALifeStorageManager::','load_game(','Game:QuickLoad','FS.r_open(', 'M_CLIENTREADY', 'request_observer_control(', 'request_native_guest_role(', 'native_guest_motion', 'net_Load(', 'net_Start(', 'Server->']:
    assert forbidden not in p,forbidden
assert 'remote_checkpoint_scene_native.hpp' in (r/'tools/patch_openxray.py').read_text()
print('REMOTE_CHECKPOINT_SCENE_SOURCE_OK actual single-use cold native map lifecycle, bounded authenticated load hold, fresh post-load challenge, no stale pulse/disk-frame gameplay Ready')
