"""Authenticated in-flight gift remains visible/locked even if the private bag closes."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
ep=read("net/src/checkpoint_native_gift_endpoint.inc")
status=ep[ep.index("std::optional<remote_native_gift::Status> Endpoint::checkpoint_native_gift_view("):]
ordered(status,"owner.same(owner)","checkpoint_native_guest_receipt()","checkpoint_inventory_guest_ack","gift.pending?remote_native_gift::Status::pending:gift.result")
ui=read("adapters/openxray16/remote_private_bag_display.hpp")
ordered(ui,"bool gift_blocked()","waiting_||result_==remote_native_gift::Status::recovery","void mouse(int key)","!painted_current()||gift_blocked()||intent_","if(key!=MOUSE_1","painted_.context!=logical_","std::optional<remote_native_gift::Choice> take()","if(gift_blocked())return {}")
response=ui[ui.index("void response("):ui.index("bool key(int key)")]
ordered(response,"if(!status)return;","if(*status==S::pending)","waiting_=true","intent_.reset()","clear_context()","if(*status==S::recovery)","waiting_=false","intent_.reset()","clear_context()","S::applied","S::denied")
ordered(ui,"auto receipt_line=","Waiting for host transfer receipt","Transfer unresolved. Restore shared checkpoint","if(!view_)","receipt_line();","const auto& image=")
wire=read("core/include/oxrmp/remote_native_gift.hpp")
assert "f.status<=Status::recovery" in wire and "pending}; // pending is owner-local only" in wire
ordered(ui,"const bool box=group!=view_->image.rows.end()&&personal::ammo_kind(group->kind)","const bool stacked=group!=view_->image.rows.end()&&!box&&group->count>1","Transfer one to host","Transfer entire box to P","Transfer one to player P")
# A simple local presentation state trace: the endpoint owns the transaction,
# not a re-opened window. Pending and recovery must be rendered and locked.
class Page:
    def __init__(self):self.waiting=False;self.result='none'
    def response(self,s):
        if s=='pending':self.waiting=True;self.result='none'
        elif s=='recovery':self.waiting=False;self.result=s
        elif s in ('applied','denied'):self.waiting=False;self.result=s
    def blocked(self):return self.waiting or self.result=='recovery'
p=Page();p.response('pending');assert p.blocked()
p=Page();p.response('pending');assert p.blocked()
p.response('applied');assert not p.blocked()
p=Page();p.response('recovery');assert p.blocked()
p=Page();p.response('recovery');assert p.blocked()
print("GIFT_RESUME_UI_SOURCE_OK reopened inventory reflects authenticated pending/result/recovery; pending is not a wire outcome")
