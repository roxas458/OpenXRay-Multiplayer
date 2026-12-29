#include "oxrmp/native_atmosphere.hpp"
#include <iostream>
#include <stdexcept>
using namespace oxrmp;
namespace na=native_atmosphere;namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("OV6 line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main()try{
    const auto level=campaign_level_id("openxray16:zaton");const bootstrap::Token token{44,71,2,7};
    const ng::View own{{17,91,{{100,200,300},9000,750},0,3,token,{5,17},5},16,12};
    const na::Scope scope{token,16,5,11,ng::game_identity(own)};
    EnvironmentState sky;sky.level=level;sky.revision=7;sky.cycle="clear";sky.effect="surge_day";sky.sky_ms=86399000;sky.clock_ms=2000;
    sky.frame_key={77,78};sky.frame_ms={86000000,400000};sky.factor_milli=10000;sky.clock_factor_milli=2000;sky.remaining_ms=12000;
    sky.shelter={ShelterPhase::target,{100,200,300}};
    const na::Zone close{11,{150,200,300},350,na::Phase::blowout},distant{13,{40000,200,300},200,na::Phase::idle};
    na::Zones zones{close,distant};CHECK(na::valid_zones(zones,na::source_limit));
    const auto nearest=na::near_zones(zones,own.body.position);CHECK(nearest&&nearest->size()==1&&nearest->front()==close);
    const na::Sample sample{sky,nearest};const na::Frame snapshot{na::Op::snapshot,scope,1,sample};
    const auto bytes=na::wire::encode(snapshot);CHECK(!bytes.empty()&&bytes[2]==6&&bytes.size()<1200);
    auto f=na::wire::decode(bytes.data(),bytes.size());CHECK(f&&f->sample==snapshot.sample&&na::same_owner(f->scope,scope));
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!na::wire::decode(bytes.data(),n));
    auto trailing=bytes;trailing.push_back(1);CHECK(!na::wire::decode(trailing.data(),trailing.size()));
    // Extended operation only: ordinary bytes remain exactly as above.
    auto with_contact=snapshot;with_contact.op=na::Op::contact_snapshot;
    with_contact.contact=na::Contact{na::ContactState::inside,own.body.position,75,91,40};
    const auto contact_bytes=na::wire::encode(with_contact);CHECK(contact_bytes.size()==bytes.size()+31);
    const auto decoded_contact=na::wire::decode(contact_bytes.data(),contact_bytes.size());
    CHECK(decoded_contact&&decoded_contact->contact&&decoded_contact->contact->state==na::ContactState::inside&&decoded_contact->contact->role==75&&decoded_contact->contact->step==91);
    for(std::size_t n=0;n<contact_bytes.size();++n)CHECK(!na::wire::decode(contact_bytes.data(),n));
    const auto contact_view=std::make_shared<const na::Frame>(*decoded_contact);
    CHECK(na::presentation(contact_view,100,own)->contact==na::ContactState::inside);
    auto changed_position=own;++changed_position.body.position[0];
    CHECK(na::presentation(contact_view,100,changed_position)->contact==na::ContactState::unknown);
    CHECK(na::presentation(contact_view,460,own)->contact==na::ContactState::unknown);
    auto invalid_contact=with_contact;invalid_contact.op=na::Op::snapshot;CHECK(na::wire::encode(invalid_contact).empty());
    invalid_contact=with_contact;invalid_contact.sample->sky.shelter={};CHECK(na::wire::encode(invalid_contact).empty());
    invalid_contact=with_contact;invalid_contact.contact->source_age_ms=250;CHECK(na::wire::encode(invalid_contact).empty());
    invalid_contact=with_contact;invalid_contact.contact->role=0;CHECK(na::wire::encode(invalid_contact).empty());
    auto unknown_contact=with_contact;unknown_contact.contact.reset();const auto unknown_bytes=na::wire::encode(unknown_contact);
    CHECK(unknown_bytes.size()==bytes.size()+1&&na::wire::decode(unknown_bytes.data(),unknown_bytes.size())&&!na::wire::decode(unknown_bytes.data(),unknown_bytes.size()-1));
    const auto opt_in=na::wire::encode({na::Op::subscribe_contact,scope,0,{}});CHECK(na::wire::decode(opt_in.data(),opt_in.size()));
    const auto latest_opt=na::wire::encode({na::Op::subscribe_latest,scope,0,{}});
    CHECK(na::wire::decode(latest_opt.data(),latest_opt.size())->op==na::Op::subscribe_latest);
    auto latest=with_contact;latest.op=na::Op::latest_snapshot;latest.sequence=3;latest.sample->sky.revision=9;
    auto latest_bytes=na::wire::encode(latest);CHECK(latest_bytes.size()==contact_bytes.size());
    const auto latest_read=na::wire::decode(latest_bytes.data(),latest_bytes.size());CHECK(latest_read&&latest_read->contact&&latest_read->op==na::Op::latest_snapshot);
    na::Mirror latest_mirror;CHECK(latest_mirror.apply(own,*f));CHECK(latest_mirror.apply(own,*latest_read));
    CHECK(!latest_mirror.apply(own,*decoded_contact)); // older reliable observation cannot replace latest
    // Explicit op8/9 idle-group extension; older snapshot byte layouts
    // do not silently grow, and actual play births must be distinct.
    const auto asset=na::idle_asset("anomaly\\idle_group");CHECK(asset&&na::idle_asset("Anomaly\\idle_group")!=asset&&!na::idle_asset("..\\bad"));
    const na::IdleParticle visible_particle{10,asset,{100,200,300},{0,0,0,32767}},
        far_particle{11,asset,{18000,200,300},{0,0,0,32767}};
    const na::IdleParticles native_particles{visible_particle,far_particle};
    const auto nearby_idle=na::near_idle(native_particles,own.body.position);
    CHECK(nearby_idle&&*nearby_idle==na::IdleParticles{visible_particle});
    CHECK(na::near_idle(native_particles,own.body.position,0)->empty()&&!na::near_idle({visible_particle,visible_particle},own.body.position));
    auto fx=latest;fx.op=na::Op::idle_snapshot;fx.sequence=4;fx.sample->sky.revision=10;fx.source_age_ms=100;fx.sample->idle_particles=nearby_idle;
    const auto fx_bytes=na::wire::encode(fx);CHECK(fx_bytes.size()==latest_bytes.size()+2+na::wire::idle_size);
    const auto fx_read=na::wire::decode(fx_bytes.data(),fx_bytes.size());CHECK(fx_read&&fx_read->sample==fx.sample);
    for(std::size_t n=0;n<fx_bytes.size();++n)CHECK(!na::wire::decode(fx_bytes.data(),n));
    auto old_fx=fx;old_fx.op=na::Op::latest_snapshot;CHECK(na::wire::encode(old_fx).empty());old_fx.sample->idle_particles.reset();CHECK(na::wire::encode(old_fx).size()==latest_bytes.size());
    const auto fx_opt=na::wire::encode({na::Op::subscribe_idle,scope,0,{}});CHECK(na::wire::decode(fx_opt.data(),fx_opt.size())->op==na::Op::subscribe_idle);
    auto malformed=fx;malformed.sample->idle_particles->front().rotation={0,0,0,0};CHECK(na::wire::encode(malformed).empty());
    malformed=fx;malformed.sample->idle_particles->push_back(visible_particle);CHECK(na::wire::encode(malformed).empty());
    malformed=fx;malformed.sample->zones.reset();CHECK(na::wire::encode(malformed).empty());
    na::Mirror fx_mirror;CHECK(fx_mirror.apply(own,*fx_read));
    CHECK(na::presentation(fx_mirror.view(),899)->idle_current&&!na::presentation(fx_mirror.view(),900)->idle_current);
    old_fx.sequence=5;old_fx.sample->sky.revision=11;CHECK(fx_mirror.apply(own,old_fx)&&!na::presentation(fx_mirror.view(),0)->idle_current);
    CHECK(!fx_mirror.apply(own,*fx_read));
    const na::BurstParticle early{{20,asset,{100,200,300},{0,0,0,32767}},1400,150},
        later{{21,asset,{100,200,300},{0,0,0,32767}},600,20};
    const na::BurstParticles actual_bursts{early,later};
    CHECK(na::valid_bursts(actual_bursts,na::burst_source_limit));
    const auto near_burst=na::near_bursts(actual_bursts,own.body.position,na::burst_limit,100);
    CHECK(near_burst&&*near_burst==actual_bursts&&na::near_bursts(actual_bursts,own.body.position,na::burst_limit,700)->size()==1);
    // Two co-located groups on opposite sides of one level. A busy group
    // must not evict four still-playing bursts near a different guest.
    na::BurstParticles crowded;
    const oxrmp::corpse_pose::Position west{100,200,300},east{50100,200,300};
    for(std::uint64_t id=1;id<=100;++id){auto row=later;row.particle.id=id;
        row.particle.origin_cm=id<=4?west:east;crowded.push_back(row);}
    const auto guest_west=na::near_bursts(crowded,west,4,0),guest_east=na::near_bursts(crowded,east,2,0);
    CHECK(guest_west&&guest_west->size()==4&&guest_west->front().particle.id==1&&guest_west->back().particle.id==4);
    CHECK(guest_east&&guest_east->size()==2&&guest_east->front().particle.id==5&&guest_east->back().particle.id==6);
    CHECK(na::near_bursts(crowded,west,0,0)->empty());
    auto bad_window=crowded;bad_window.back().particle.id=1;CHECK(!na::near_bursts(bad_window,west,4,0));
    CHECK(na::near_bursts(crowded,west,4,600)->empty());
    auto burst=fx;burst.op=na::Op::burst_snapshot;burst.sequence=6;burst.sample->sky.revision=12;burst.sample->bursts=near_burst;
    const auto burst_bytes=na::wire::encode(burst);CHECK(burst_bytes.size()==fx_bytes.size()+2+2*na::wire::burst_size);
    const auto burst_read=na::wire::decode(burst_bytes.data(),burst_bytes.size());CHECK(burst_read&&burst_read->sample==burst.sample);
    for(std::size_t n=0;n<burst_bytes.size();++n)CHECK(!na::wire::decode(burst_bytes.data(),n));
    auto wrong_burst=burst;wrong_burst.op=na::Op::idle_snapshot;CHECK(na::wire::encode(wrong_burst).empty());
    wrong_burst=burst;wrong_burst.sample->bursts->front().duration_ms=100;CHECK(na::wire::encode(wrong_burst).empty());
    wrong_burst=burst;wrong_burst.sample->bursts->back().age_ms=550;CHECK(na::wire::encode(wrong_burst).empty());
    na::BurstEdges edges;CHECK(!edges.take(19)&&edges.seed({early})&&!edges.take(20)&&edges.take(21)&&!edges.take(21)&&!edges.take(19));
    CHECK(!edges.seed({})&&edges.take(22)); // missing window cannot clear one-shot highwater
    // Four actual simultaneous births, two renderer attempts in the first
    // owner frame. The other two stay pending, only for the exact same
    // current source and a non-extended age/deadline. Taking consumes first.
    auto third=later;third.particle.id=22;auto fourth=later;fourth.particle.id=23;
    const na::BurstParticles four{early,later,third,fourth};
    na::BurstPending pending;
    pending.frame(four,{20,21,22,23},100,1000);CHECK(pending.size()==4);
    const auto first=pending.take(1000),second=pending.take(1001);
    CHECK(first&&first->source.particle.id==20&&second&&second->source.particle.id==21&&pending.size()==2);
    pending.frame({third,fourth},{},50,1050); // younger arrival age cannot renew a deferred deadline
    CHECK(pending.size()==2);
    const auto delayed_third=pending.take(1050),delayed_fourth=pending.take(1050);
    CHECK(delayed_third&&delayed_third->source.particle.id==22&&delayed_third->live_age(1050)==170);
    CHECK(delayed_fourth&&delayed_fourth->source.particle.id==23&&!pending.size()&&!pending.take(1050));
    pending.frame(four,{},50,1060);CHECK(!pending.size()); // no retry after failed resource lookup / Play
    pending.frame({third,fourth},{22,23},100,2000);CHECK(pending.size()==2);
    pending.frame({third},{},120,2020);CHECK(pending.size()==1);
    pending.frame({third,fourth},{},140,2040);CHECK(pending.size()==1); // fourth was absent; not replayable
    auto different=third;++different.particle.origin_cm[0];
    pending.frame({different},{},140,2050);CHECK(!pending.size());
    pending.frame({third},{22},450,3000);CHECK(pending.size()==1);
    pending.frame({third},{},0,3031);CHECK(!pending.size()); // effective age 501 despite a younger packet
    pending.frame({third},{22},0,4000);CHECK(pending.size());
    pending.frame({third},{},0,3999);CHECK(!pending.size());
    pending.frame({fourth},{23},20,5000);CHECK(pending.size());pending.clear();
    pending.frame({fourth},{},30,5010);CHECK(!pending.size());
    CHECK(na::burst_current(early,900)&&!na::burst_current(early,1000)&&!na::burst_current(later,580));
    CHECK(fx_mirror.apply(own,*burst_read)&&na::presentation(fx_mirror.view(),200)->source_elapsed_ms==300);
    const auto burst_opt=na::wire::encode({na::Op::subscribe_burst,scope,0,{}});CHECK(na::wire::decode(burst_opt.data(),burst_opt.size())->op==na::Op::subscribe_burst);
    auto ahead=latest;ahead.sequence=4;ahead.sample->sky.revision=10;ahead.scope.actor_sequence=own.sequence+1;
    CHECK(!latest_mirror.apply(own,ahead)); // UDP channel overtook actor identity, no stale renewal
    auto new_owner=own;++new_owner.sequence;CHECK(latest_mirror.apply(new_owner,ahead));
    CHECK(!na::presentation(latest_mirror.view(),na::ttl_ms));
    na::Mirror mirror;CHECK(mirror.apply(own,*f));CHECK(!mirror.apply(own,*f));
    auto repeated=snapshot;repeated.sequence=2;CHECK(!mirror.apply(own,repeated)); // never renew a stale host sample
    auto changed=snapshot;changed.sequence=3;changed.scope.actor_sequence=12;changed.sample->sky.revision=8;changed.sample->zones=std::nullopt;
    CHECK(mirror.apply(own,changed)&&!mirror.view()->sample->zones);
    auto wrong=changed;wrong.sequence=4;wrong.sample->sky.revision=9;wrong.scope.grant++;
    CHECK(!mirror.apply(own,wrong));wrong=changed;wrong.sequence=4;wrong.scope.actor_sequence=13;wrong.sample->sky.revision=9;CHECK(!mirror.apply(own,wrong));
    wrong=changed;wrong.sequence=4;wrong.sample->sky.revision=9;wrong.sample->sky.level++;CHECK(!mirror.apply(own,wrong));
    const auto timed=na::presentation(mirror.view(),200);CHECK(timed&&timed->timing.sky_ms==1000&&timed->timing.clock_ms==2400&&timed->timing.remaining_ms==10000);
    auto aimed=own;aimed.body.position={400,600,300};const auto target=na::presentation(mirror.view(),200,aimed);
    CHECK(target&&target->has_shelter_distance&&target->shelter_m==5);
    ++aimed.grant;CHECK(!na::presentation(mirror.view(),200,aimed));
    CHECK(!na::presentation(mirror.view(),na::ttl_ms));
    // Host sample can have waited before sending. Its actual monotonic source
    // age must count toward interpolation and total expiry, not a new lease.
    auto delayed=changed;delayed.source_age_ms=1000;const auto delayed_bytes=na::wire::encode(delayed);
    const auto decoded_delay=na::wire::decode(delayed_bytes.data(),delayed_bytes.size());CHECK(decoded_delay&&decoded_delay->source_age_ms==1000);
    const auto aged=na::presentation(std::make_shared<const na::Frame>(delayed),200);
    CHECK(aged&&aged->timing.sky_ms==11000&&aged->timing.remaining_ms==0);
    CHECK(!na::presentation(std::make_shared<const na::Frame>(delayed),1000));
    auto bad=sample;bad.zones=na::Zones{close,close};CHECK(!na::valid(bad));bad.zones=na::Zones{{11,{150,200,300},0,na::Phase::idle}};CHECK(!na::valid(bad));
    const na::Frame withdraw{na::Op::withdraw,changed.scope,4,{}};CHECK(mirror.apply(own,withdraw)&&!mirror.view()&&!mirror.apply(own,changed));
    const auto req=na::wire::encode({na::Op::subscribe,scope,0,{}});CHECK(na::wire::decode(req.data(),req.size()));
    // A queued request is not a projection. Retry each missing layer at
    // most four times, only on the current exact role. An older host may
    // return base weather; optional upgrades remain bounded independently.
    na::SubscribeRetry retry;
    for(auto op:{na::Op::subscribe,na::Op::subscribe_contact,na::Op::subscribe_latest,na::Op::subscribe_idle}){
        CHECK(retry.due(op,1000));retry.sent(op,1000);CHECK(!retry.due(op,1699)&&retry.due(op,1700));
    }
    retry.observe(na::Op::snapshot);CHECK(!retry.due(na::Op::subscribe,1700)&&retry.due(na::Op::subscribe_contact,1700));
    retry.observe(na::Op::latest_snapshot);CHECK(!retry.due(na::Op::subscribe_contact,1700)&&!retry.due(na::Op::subscribe_latest,1700));
    CHECK(retry.due(na::Op::subscribe_idle,1700));retry.sent(na::Op::subscribe_idle,1700);
    CHECK(retry.due(na::Op::subscribe_idle,2400));retry.sent(na::Op::subscribe_idle,2400);
    CHECK(retry.due(na::Op::subscribe_idle,3100));retry.sent(na::Op::subscribe_idle,3100);
    CHECK(!retry.due(na::Op::subscribe_idle,3800)&&!retry.due(na::Op::subscribe_idle,10000));
    na::SubscribeRetry idle_seen;idle_seen.sent(na::Op::subscribe_idle,1000);
    idle_seen.observe(na::Op::idle_snapshot); // even a known empty or unavailable particle group is a real negotiated receipt
    CHECK(!idle_seen.due(na::Op::subscribe_idle,1700));idle_seen.observe(na::Op::latest_snapshot);CHECK(!idle_seen.due(na::Op::subscribe_idle,1700));
    CHECK(idle_seen.due(na::Op::subscribe_burst,1700));idle_seen.sent(na::Op::subscribe_burst,1700);idle_seen.observe(na::Op::burst_snapshot);
    CHECK(!idle_seen.due(na::Op::subscribe_burst,2400));
    na::SubscribeRetry revoked;revoked.observe(na::Op::withdraw);CHECK(!revoked.due(na::Op::subscribe,1000)&&!revoked.due(na::Op::subscribe_idle,1000));
    std::cout<<"native OV6 sky/WFX/zone scope, real host revision/expiry/withdrawal and bounded codec OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
