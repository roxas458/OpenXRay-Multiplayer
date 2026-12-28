"""Source and bounded timing model of a click crossing a same-edition refresh.
No fixture compilation, ENet startup, game execution or retail data."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(n):return (R/n).read_text(encoding="utf-8")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
state=read("net/src/checkpoint_native_bag_state.inc")
ordered(state, "struct Published","prior_serial","prior_at","matches(","edition!=expected_edition","serial==basis","prior_serial==basis","remote_native_bag::view_ttl")
provider=read("net/src/checkpoint_native_bag_impl.inc")
ordered(provider,"std::optional<CheckpointBagPeer::Published> published","*source,packet.serial,packet.edition,now","published->edition==state.published->edition","published->source.same(state.published->source)","published->prior_serial=state.published->serial","published->prior_at=state.published->at","checkpoint_bag_send","state.published=std::move(published)")
host=read("net/src/checkpoint_native_gift_impl.inc")
ordered(host,"checkpoint_gift_verify(*grant,*f,true)","f->serial!=state.received+1","pub->matches(f->choice.basis,f->choice.edition,now)","pub->source.valid()","rg::selectable_for","state.pending=CheckpointGiftPeer::Pending{{*f,pub->source},now}")
assert "a.source.same(accepted.before)" in read("adapters/openxray16/remote_gift_registry.inc")
for token in ("row->bag_edition.published.reset()","revoke_checkpoint_native_gift_target_bag"):
    assert token in read("net/src/checkpoint_native_gift_endpoint.inc")
assert "state.published->edition!=state.editions.id())state.published.reset();" in read("net/src/checkpoint_native_bag_endpoint.inc")
ui=read("adapters/openxray16/remote_private_bag_display.hpp")
take=ui[ui.index("std::optional<remote_native_gift::Choice> take()"):ui.index("void submitted(")]
ordered(take,"auto one=intent_","intent_.reset()","if(gift_blocked())return {}","one->edition!=view_->edition","remote_native_gift::selectable_for","std::find(targets_.begin()","return one;")
assert "one->basis=" not in take
endpoint=read("net/src/checkpoint_native_gift_endpoint.inc")
assert "local.bag_edition.mirror.matches(choice.basis,choice.edition,*ack,now)" in endpoint
mirror=read("core/include/oxrmp/remote_native_bag.hpp").split("class Mirror final",1)[1]
ordered(mirror,"if(visible_&&visible_->edition==packet.edition&&visible_->image==*packet.image)","prior_serial_=visible_->serial","prior_received_=received_","prior_age_=source_age_","else clear_prior()","else{visible_.reset();clear_prior();}","void withdraw()noexcept{visible_.reset();clear_prior();}","bool matches(","current=view(ack,now)","current->edition!=edition","prior_serial_==basis","now-prior_received_+std::chrono::milliseconds(prior_age_)<view_ttl")
# Host-owned two-slot model: each publication replaces the prior, retaining
# only the immediately previous proven equivalent edition and native birth.
class Host:
    def __init__(self):self.current=self.prior=None
    def publication(self,serial,edition,units,at):
        if units is None:self.current=self.prior=None;return
        old=self.current
        self.prior=old if old and old[1:3]==(edition,units) else None
        self.current=(serial,edition,units,at)
    def matches(self,basis,edition,actual,at):
        if not self.current:return False
        return any(s and s[:2]==(basis,edition) and s[2]==actual and 0<=at-s[3]<1500 for s in (self.current,self.prior))
# 150/200 ms RTT, asymmetric latency and every click in the entire
# effective edition before the next response. The actual engine execution
# still checks current private bag equality, not this model.
for outbound,inbound in ((75,75),(100,100),(150,50),(20,180)):
    h=Host()
    for click in range(750+inbound,1500+inbound,5):
        h.publication(1,7,("born-A","born-B"),750)
        if click+outbound>=1500:h.publication(2,7,("born-A","born-B"),1500)
        if click+outbound<2250:
            assert h.matches(1,7,("born-A","born-B"),click+outbound)
        assert not h.matches(1,7,("born-C","born-B"),click+outbound)
# Replacement even with identical visible count must advance edition.
h=Host();h.publication(1,7,("A","B"),0);h.publication(2,8,("C","B"),750)
assert not h.matches(1,7,("C","B"),800)
# Same proof but expired, revoked or more than one historical publication.
h.publication(3,8,("C","B"),1500)
assert h.matches(2,8,("C","B"),1600) and not h.matches(2,8,("C","B"),2250)
h.publication(4,8,("C","B"),2250);assert not h.matches(2,8,("C","B"),2251)
h.publication(5,0,None,2300);assert not h.matches(4,8,("C","B"),2301)
print("GIFT_EDITION_CROSSING_SOURCE_OK unchanged OH refresh crossing at 150-200ms; edited, expired, revoked and too-old proofs rejected")
