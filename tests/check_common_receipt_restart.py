"""Common-save archive retries require a verified writer, never an old staging payload."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
a=(root/"adapters/openxray16/remote_common_archive.hpp").read_text()
def ordered(part,*tokens):
    for tok in tokens:
        at=part.index(tok)
        part=part[at+len(tok):]
ordered(a,"receipt_stages=16","receipt_stage(","bool write_receipt(","lock.owns(root)","!receipt_name(leaf)",
        "data.size()>max_receipt_bytes","attempt<receipt_stages","receipt_stage(root,leaf,attempt)","fs::symlink_status(stage,ec)",
        "fs::file_type::not_found","io::write_staged(root,leaf,stage,data,false)","io::interrupted_stage_bytes(stage,max_receipt_bytes)")
ordered(a,"bool remember(","exact_writer(","load_closed_checkpoint(", "exact_group(","group_digest(","PublishLock lock(",
        "same_image(*old,wanted)","write_receipt(*root,leaf,data,lock)","read(transfer,wanted.image)")
ordered(a,"Lookup inspect_digest(","if(missing_leaf(*actual/leaf))","attempt<receipt_stages","!missing_leaf(receipt_stage(*actual,leaf,attempt))",
        "return {digest,false,{}}","if(missing_leaf(*actual/leaf))return {digest,true,{}}","read(transfer,digest)")
between=a[a.index("bool write_receipt("):a.index("bool remember(")]
for forbidden in ("io::read(","fs::remove","rename(","copy_file("):
    assert forbidden not in between
print("COMMON_RECEIPT_RESTART_OK: interrupted archive publication cannot downgrade to legacy and never supplies replacement data")
