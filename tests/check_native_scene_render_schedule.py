"""Read-only validation of canonical renderer creation fairness and actual local asset retry."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
core=(r/'core/include/oxrmp/scene_render_schedule.hpp').read_text()
view=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
def ordered(text,*needles):
    at=-1
    for needle in needles:at=text.index(needle,at+1)
assert 'RenderLane::host,RenderLane::companions,RenderLane::corpse' in core
assert 'RenderLane::dying,RenderLane::ground,RenderLane::props,RenderLane::living' in core
ordered(core,'if(current_&&*current_==device_frame)return order_;','current_=device_frame;created_=0;','render_lanes[(next_+i)%order_.size()]','next_=(next_+1)%order_.size()')
assert 'void reset()noexcept{next_=0;}' in core # no same-frame refund
assert 'render_schedule_.reset()' in view
update=view[view.index('void update(const Endpoint& peer'):view.index('std::uint64_t main_pass_submissions')]
ordered(update,'const bool native_scene_budget=','observe_lifecycle(','render_schedule_.frame(Device.dwFrame)','auto& created=render_schedule_.created()','for(const auto lane:order)switch(lane)','choose_npc_name(peer,verified)')
for lane in ('host','companions','corpse','dying','ground','props','living'):
    assert update.count('case npc_scene::RenderLane::'+lane+':')==1
assert update.count('created=render_schedule_.created()')==1 and 'unsigned created=0' not in update
assert 'if(!rows){pool_.clear();return;}' in view
living=view[view.index('void update_living('):view.index('bool present_camera_basis(')]
ordered(living,'current_life(r.id,LifePhase::living)','pool_.erase','if(e.model!=r.model)','e.pose.accept(rows->sequence','e.pose.sample(now)','!bounds.contains(at)','!e.mesh&&created<2','models_.get(r.model)','FS.exist','std::make_unique<Mesh>','e.mesh->place')
assert 'distance_to_sqr(at)>22500.f' in living and 'e.mesh->hide()' in living
assert 'native_context(' not in living
# Local VFS enumeration must not commit an incomplete/oversized listing.
ordered(core,'if(now<retry_)return {};','built_=false;files_.clear();retry_=now+std::chrono::seconds(2);','std::map<std::uint64_t,std::string> staged;','for(const auto* root:roots)','if(++count>max_entries_per_root)','if(!complete||rejected)return {};','files_.swap(staged);built_=true;retry_=now+std::chrono::seconds(10)')
assert 'static constexpr std::array<const char*,2> roots{"actors\\\\","monsters\\\\"}' in core
assert 'i.first->second.clear()' in core and 'if(!id)return {};' in core
models=view[view.index('class Models final'):view.index('#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)',view.index('class Models final'))]
ordered(models,'FS.path_exist("$game_meshes$")','FS.m_Flags.test(CLocatorAPI::flNeedRescan)','clear();return {};','catalog_.get','FS.file_list_open','if(!files)return false','FS.file_list_close','files->size()>npc_scene::LocalModelCatalog::max_entries_per_root','if(!leaf||!offer(leaf))return false')
assert 'if(FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))models_.clear();' in view
if len(sys.argv)>1:
    source=(Path(sys.argv[1])/'src/xrCore/LocatorAPI.cpp').read_text()
    fs=source[source.index('xr_vector<pstr>* CLocatorAPI::file_list_open(pcstr _path'):source.index('size_t CLocatorAPI::file_list(')]
    assert 'if (I == m_files.end())\n        return nullptr;' in fs
    assert 'dest->push_back(xr_strdup(entry_begin));' in fs and 'FS_RootOnly' in fs
    assert 'xr_delete(lst);' in fs
print('NATIVE_SCENE_RENDER_SCHEDULE_SOURCE_OK bounded fair actual renderer allocations, canonical current pose tracking, transactional mounted local model catalog')
