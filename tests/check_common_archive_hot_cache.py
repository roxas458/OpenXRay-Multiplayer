"""Archived group identity is independent of whether the transfer pair remains on disk."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8-sig")
def order(s,*xs):
    for x in xs:
        at=s.index(x)
        s=s[at+len(x):]
a="adapters/openxray16/"
archive=read(a+"remote_common_archive.hpp")
order(archive,"struct Lookup","Digest image","bool absent","std::optional<Receipt> receipt","bool missing_leaf(",
      "fs::symlink_status(file,ec)","fs::file_type::not_found","Lookup inspect_digest(","dropin_local::seeded(transfer)",
      "if(missing_leaf(root))","directory(transfer,false)","if(missing_leaf(*actual/leaf))","read(transfer,digest)")
order(archive,"Lookup inspect_selected(","sha256(stock.data(),stock.size())","inspect_digest(transfer,digest)",
      "m.campaign!=live.campaign","r.receipt.reset()")
target=read(a+"remote_manual_load.hpp")
order(target,"select_saved_image", "remote_common_archive::inspect_selected(transfer,live,stock)",
      "!lookup.absent&&!lookup.receipt", "if(lookup.receipt)", "return SelectedImage",
      "candidate->bytes!=stock", "if(!exact||!image)return {};",
      "checkpoint_digest::Digest selected_digest_","std::optional<remote_common_archive::Receipt> archive_receipt_",
      "select_saved_image(live,transfer,std::move(*stock))",
      "remote_common_archive::matches_group(*chosen->archive,group.members)",
      "out.current(true)")
order(target,"bool current(bool disk=false)", "load_closed_checkpoint(", "pending_inventory::same_members(saved.members,group_)",
      "inspect_digest(transfer_,selected_digest_)","!lookup.receipt", "lookup.absent&&!archive_receipt_",
      "same_group_key(lookup.receipt->package,package_)","matches_group(*lookup.receipt,saved.members)",
      "same_image(*archive_receipt_,*lookup.receipt)")
print("COMMON_ARCHIVE_HOT_CACHE_OK present malformed/mismatched archive or modified group cannot be accepted by legacy transfer-cache fallback")
# Archived saves must remain selectable using their own verified original
# stock bytes, even while the disposable transfer cache is busy or over quota.
# Only a genuinely absent historical receipt may enter the legacy cache path.
selection=target[target.index('inline std::optional<SelectedImage> select_saved_image('):target.index('class Target final')]
order(selection,'remote_common_archive::inspect_selected(transfer,live,stock)',
      '!lookup.absent&&!lookup.receipt','if(lookup.receipt)','campaign_target(live.target,lookup.receipt->package.base)',
      'pinned->bytes=std::move(stock)','return SelectedImage','CacheUseLock lock(transfer,false)',
      'dropin_local::max_cache_entries','candidate->bytes!=stock')

order(target,"bool matches(const pending_inventory::LoadedCheckpoint& actual)", "actual.stock_image==selected_digest_", "same_checkpoint(actual.key,key())", "current()")
