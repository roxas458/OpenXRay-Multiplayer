"""Both personal and complete group Win32 stage writes flush verified bytes before rename."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=(root/"core/src/personal_profile_store.cpp").read_text()
def order(s,*xs):
    for x in xs:
        at=s.index(x)
        s=s[at+len(x):]
helper=src.split("bool flush_exact_windows_stage(",1)[1].split("#endif",1)[0]
order(helper,"expected.empty()","CreateFileW(stage.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING",
      "FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_WRITE_THROUGH","INVALID_HANDLE_VALUE",
      "GetFileType(file)==FILE_TYPE_DISK","GetFileInformationByHandle(file,&info)","info.nNumberOfLinks==1",
      "FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY","info.nFileSizeHigh","expected.size()",
      "ReadFile(file,block.data(),wanted,&got,nullptr)","got==wanted","std::equal(block.begin(),block.begin()+got,expected.data()+offset)",
      "if(ok)ok=FlushFileBuffers(file)!=0","CloseHandle(file)!=0&&ok")
for fn,stage,buf in (("bool publish(", "profile.pending", "bytes"),("bool publish_group(", "checkpoint.pending", "data")):
    publisher=src.split(fn,1)[1].split("#endif",1)[0]
    order(publisher,stage,"std::ofstream out(stage","out.flush();out.close()", "const auto reread=read",
          "#if defined(_WIN32)",f"if(!flush_exact_windows_stage(stage,{buf}))return false",
          "MoveFileExW(stage.c_str(),final.c_str()", "MOVEFILE_WRITE_THROUGH", "#else", "::fsync(")
    assert "MOVEFILE_REPLACE_EXISTING" in publisher if stage=="profile.pending" else "MOVEFILE_REPLACE_EXISTING" not in publisher
# A stage never becomes a committed profile by itself; the crash recovery
# census remains read-only and the original POSIX flush/publish path remains.
census=src.split("bool closed_members(",1)[1].split("bool publish_group(",1)[0]
order(census,'leaf=="profile.pending"',"!plain(item.path(),false)","item.file_size()>max_bytes","continue;")
assert "::fsync(dir)" in src and "::link(stage.c_str(),final.c_str())" in src and "::unlink(stage.c_str())" in src
print("WIN_PROFILE_DURABLE_STAGE_OK same exclusive Win32 stage handle verifies bytes and explicitly flushes data before atomic publication")
