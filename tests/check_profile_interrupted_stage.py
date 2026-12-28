"""An incomplete fixed profile staging file cannot invalidate a committed group."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=(root/"core/src/personal_profile_store.cpp").read_text()
def order(s,*xs):
    for x in xs:
        at=s.index(x)
        s=s[at+len(x):]
order(src,"bool plain(","fs::symlink_status(p)","is_regular_file(st)","FILE_ATTRIBUTE_REPARSE_POINT","fs::hard_link_count(p)==1")
order(src,"class Guard","CreateFileW","OPEN_ALWAYS","FILE_FLAG_OPEN_REPARSE_POINT","flock(fd_,LOCK_EX|LOCK_NB)")
census=src.split("bool closed_members(",1)[1].split("bool publish_group(",1)[0]
order(census,"approved.size()>3","std::vector<bool> matched","fs::directory_iterator(root)","++entries>approved.size()+3",
      'leaf=="store.lock"', "leaf==checkpoint_folder", 'leaf=="profile.pending"',
      "!plain(item.path(),false)","item.file_size()>max_bytes","continue;",
      'digits(campaign)+"_"+digits(group[i].key.player())+".oprf"', "read(item.path(),member.key)", "prior->revision!=member.expected_revision",
      "retains_wound_knowledge","retains_metabolism_knowledge","matched[selected]=true","std::all_of(matched.begin(),matched.end()")
stage=census.split('leaf=="profile.pending"',1)[1].split('std::size_t selected',1)[0]
for forbidden in ("read(", "decode(", "remove(", "rename(", "publish(", "ofstream"):
    assert forbidden not in stage, forbidden
for entry,next_entry in (("Store::load_closed_checkpoint(", "Store::seal_closed_checkpoint("),
                         ("Store::seal_closed_checkpoint(", "Store::seal_closed_checkpoint_enroll("),
                         ("Store::copy_closed_checkpoint(", None)):
    s=src.split(entry,1)[-1]
    if next_entry:s=s.split(next_entry,1)[0]
    assert 'Guard lock(root/"store.lock")' in s and "closed_members(" in s,entry
print("PROFILE_INTERRUPTED_STAGE_OK only exact bounded uncommitted stage is inert under Store lock; full real roster still mandatory")
