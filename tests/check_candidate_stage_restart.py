"""Existing incomplete candidate stage cannot permanently veto a verified new host writer."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8-sig")
def order(s,*xs):
    for x in xs:
        at=s.index(x)
        s=s[at+len(x):]
a="adapters/openxray16/"
files=read(a+"dropin_local_files.hpp")
order(files,"bool write_staged(","tmpdir.parent_path()!=dir","!make_private_leaf(tmpdir)",
      "struct Cleanup","fs::remove(t,e)","std::ofstream out(temp","equal_bytes(temp,data)","MoveFileExW")
order(files,"bool write(const fs::path& dir,","write_staged(dir,generated,dir/(generated+\".writing\"),data,replace)")
order(files,"interrupted_stage_bytes(","private_dir(stage)","directory_iterator(stage)","++entries>1",
      'filename()!="payload"',"ordinary(item.path(),false)","fs::hard_link_count(item.path())!=1","size>cap",
      "bool interrupted_candidate_stage(","interrupted_stage_bytes(stage,cap).has_value()")
stage=files.split("interrupted_stage_bytes(",1)[1].split("bool write_candidate(",1)[0]
for forbidden in ("read(", "remove(", "rename(", "ofstream"):
    assert forbidden not in stage,forbidden
order(files,"bool write_candidate(", "locked.owns(dir)", "data.size()>cap", "attempt<16",
      '"candidate.bin.writing"', "fs::symlink_status(stage,ec)", "fs::file_type::not_found",
      'write_staged(dir,"candidate.bin",stage,data,replace)', "interrupted_candidate_stage(stage,cap)")
package=read(a+"dropin_local_package.hpp")
order(package,"bool publish(", "io::PublishLock locked(dir)","discover_unlocked(dir)","exists&&(!old||old->campaign!=m.campaign)",
      'write_export(dir,m.slot+".scop"','write_export(dir,m.slot+".baseline"','io::write_candidate(dir,blob,exists,locked,format::max_bytes)',
      "if(ok&&old)detail::remember_retirement")
print("CANDIDATE_RESTART_STAGE_OK new exact pointer publication under original writer lock; aborted candidate stages remain untouched and untrusted")
