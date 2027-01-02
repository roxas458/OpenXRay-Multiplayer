#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include "saved_guest_profiles.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;
#define CHECK(x) do{if(!(x)){std::cerr<<"checkpoint transport line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
namespace oxrmp::native_guest {
class Registry{
    lifetime::Owner registry_,actor_,client_,role_,body_;
public:
    lifetime::Mark role_lifetime()const{return role_.mark();}
    native_guest_actor::Observation observation(const observer_control::Lease& lease,const personal::Binding& member,companion_input::BodyPose pose)const{
        return {17,91,pose,0,3,lease.offer().token,member.player(),lease.world()};
    }
    native_guest_actor::Evidence descriptor(const observer_control::Lease& lease,const personal::Binding& member,companion_input::BodyPose pose){
        namespace ng=native_guest_actor;const auto row=observation(lease,member,pose);
        return ng::Evidence(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),lease,member,row,[row]{return std::optional<ng::Observation>(row);},[]{
            return std::optional<ng::GameClock>({86400000ULL*1300,86400000ULL*1300+456789,86400000ULL*1500+12,9.125f,.00027f,56000,-1,1,1,2,false});});
    }
    native_solved_body::HostEvidence solved(const observer_control::Lease& lease,const personal::Binding& member,companion_input::BodyPose pose,std::uint64_t step=12){
        namespace ng=native_guest_actor;namespace ns=native_solved_body;
        const auto row=observation(lease,member,pose);
        const ns::NativeSample sample{{77,step},ns::Sample{row.body,row.pitch,{.7f,1.6f,.7f},.35f,{0,0,0},step,.02f,double(step)*.02,
            ns::Stance::standing,false,false,true,false,true}};
        return ns::HostEvidence(ns::HostSource(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),role_.mark(),body_.mark()),
            lease,member,row,77,[sample]{return std::optional<ns::NativeSample>(sample);});
    }
    native_guest_role::HostEvidence role(const observer_control::Lease& lease,const personal::Binding& member,const native_guest_role::Scope& exact,std::uint64_t step=12){
        namespace ng=native_guest_actor;namespace nr=native_guest_role;
        return nr::HostEvidence(nr::HostSource(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),role_.mark(),body_.mark()),
            lease,member,exact,[step]{return std::optional<nr::Solved>({77,step});});
    }
};
}

int main(int argc,char** argv){
#ifndef _WIN32
    return 0; // the authenticated preflight has no portable insecure fallback
#else
    const bool delayed_role=argc==4&&std::string_view(argv[1])=="--delayed-role-interest";
    const bool pre_or_reconnect=argc==2&&std::string_view(argv[1])=="--pre-or-reconnect";
    const bool menu_loopback=argc==2&&std::string_view(argv[1])=="--menu-loopback";
    const auto fixed_secondary=delayed_role?std::stoul(argv[2]):0;
    const auto relay_port=delayed_role?std::stoul(argv[3]):0;
    CHECK(!delayed_role||(fixed_secondary>1024&&fixed_secondary<=65535&&relay_port>1024&&relay_port<=65535&&relay_port!=fixed_secondary));
    const party_profile::World world{{31,32},{33,34}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"transfer-fixture"),wire_version};
    // The additional relay fixture may run alongside the original tests,
    // but must never share their protected enrollment namespace.
    const personal::Guid campaign=menu_loopback?personal::Guid{90220,44411}:delayed_role?personal::Guid{90218,std::uint64_t(fixed_secondary)}:
        pre_or_reconnect?personal::Guid{90219,44411}:personal::Guid{90217,44411};
    // Explicit Windows fixture only. Auth enrollment has a fresh random
    // stable member and deletes only its exact created private test record.
    auto invitation=ra::enroll_host(profile,campaign,true);CHECK(invitation);
    struct Cleanup{const Profile& p;personal::Guid campaign,member;
        ~Cleanup(){(void)ra::revoke(ra::Role::host,p,campaign,member,true);(void)ra::revoke(ra::Role::guest,p,campaign,member,true);}
    } cleanup{profile,campaign,invitation->member};
    auto host_credential=ra::load(ra::Role::host,profile,campaign,invitation->member,true);
    auto code=ra::export_invitation(*invitation,true);CHECK(host_credential&&code);
    auto guest_credential=ra::import_invitation(profile,campaign,*code,true);
    for(auto& c:*code)c=0;code.reset();CHECK(guest_credential);
    // A second independent stable member proves that retirement, approval
    // and heartbeat state do not alias the first socket or installation.
    auto other_invitation=ra::enroll_host(profile,campaign,true);CHECK(other_invitation);
    Cleanup cleanup_other{profile,campaign,other_invitation->member};
    auto other_host_credential=ra::load(ra::Role::host,profile,campaign,other_invitation->member,true);
    auto other_code=ra::export_invitation(*other_invitation,true);CHECK(other_host_credential&&other_code);
    auto other_guest_credential=ra::import_invitation(profile,campaign,*other_code,true);
    for(auto& c:*other_code)c=0;other_code.reset();CHECK(other_guest_credential);
    auto mutable_image=std::make_shared<Bytes>(24589,0x44);
    auto& image=*mutable_image;image[0]=image[1]=image[2]=image[3]=0xff;image[4]=1;image[5]=image[6]=image[7]=0;
    image[8]=24;image[9]=image[10]=image[11]=0;
    std::shared_ptr<const Bytes> immutable=mutable_image;mutable_image.reset();
    const bootstrap::BaselineId base{71,campaign_level_id(profile.adapter),ct::fingerprint(image.data(),image.size()),image.size(),1};
    const auto content=checkpoint_digest::sha256("fixture mounted",15);lifetime::Owner source;
    // Native menu host's exact control socket is an owner-only ephemeral
    // loopback listener. The user-facing same-PC service stays independently
    // bound on 127.0.0.1:public_port with the actual OE2 / OM checkpoint path.
    if(menu_loopback){
        CHECK(local_ipv4("127.0.0.2")&&!checkpoint_ipv4_candidate("127.0.0.2")&&
              !checkpoint_host_ipv4("127.0.0.2")&&!checkpoint_guest_ipv4("127.0.0.2")&&
              checkpoint_host_ipv4("127.0.0.1")&&checkpoint_guest_ipv4("127.0.0.1"));
        auto loop_invite=ra::enroll_host(profile,campaign,true);CHECK(loop_invite);
        Cleanup cleanup_loop{profile,campaign,loop_invite->member};
        const auto loop_host=ra::load(ra::Role::host,profile,campaign,loop_invite->member,true);CHECK(loop_host);
        Endpoint control,ordinary_intruder,misdirected,loop_reader;
        std::uint16_t public_port=47560;
        CHECK(!control.listen(0,profile)&&!control.listen_native_menu_control(0,profile)&&
              control.listen_native_menu_control(public_port,profile)&&control.ready());
        const auto internal_port=control.native_menu_control_port();
        CHECK(internal_port&&internal_port!=public_port&&control.native_menu_control_port()==internal_port);
        lifetime::Owner attachment,writer;
        CHECK(!control.attach_checkpoint_transfer_listener(internal_port,profile,campaign,base,991,"127.0.0.1",{loop_host},attachment.mark(),true));
        while(public_port<47600&&!control.attach_checkpoint_transfer_listener(public_port,profile,campaign,base,991,"127.0.0.1",{loop_host},attachment.mark(),true))++public_port;
        CHECK(public_port<47600&&public_port!=internal_port&&control.publish_attached_checkpoint_transfer(
            attachment.mark(),profile,campaign,base,content,immutable,writer.mark()));
        CHECK(ordinary_intruder.connect(internal_port,profile,"127.0.0.1")&&
              misdirected.connect_checkpoint_transfer(internal_port,"127.0.0.1",world,true)&&
              loop_reader.connect_checkpoint_transfer(public_port,"127.0.0.1",world,true));
        const auto wait_loop=[&](auto condition){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(7);
            while(std::chrono::steady_clock::now()<end){control.poll();ordinary_intruder.poll();misdirected.poll();loop_reader.poll();
                if(condition())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}return false;};
        CHECK(wait_loop([&]{return loop_reader.checkpoint_transfer_selection().has_value();}));
        const auto loop_offer=loop_reader.checkpoint_transfer_selection();CHECK(loop_offer&&
              !ordinary_intruder.is_ready()&&!misdirected.checkpoint_transfer_selection()&&control.sync_members().empty());
        CHECK(loop_reader.begin_checkpoint_ip_pairing(*loop_offer,content,true));
        CHECK(wait_loop([&]{return control.pending_checkpoint_ip_pairings(attachment.mark()).size()==1;}));
        const auto pending=control.pending_checkpoint_ip_pairings(attachment.mark()).front();
        CHECK(pending.address=="127.0.0.1"&&pending.code==loop_reader.checkpoint_ip_pairing_code()&&
              control.approve_checkpoint_ip_pairing(attachment.mark(),pending.id,loop_host,true));
        CHECK(wait_loop([&]{return bool(loop_reader.checkpoint_ip_pairing_credential());}));
        const auto local_key=loop_reader.checkpoint_ip_pairing_credential();
        CHECK(local_key&&local_key->binding().player()==loop_invite->member&&
              loop_reader.authorize_checkpoint_transfer(*loop_offer,content,local_key,true));
        CHECK(wait_loop([&]{return loop_reader.received_checkpoint_transfer().has_value();}));
        CHECK(loop_reader.received_checkpoint_transfer()->member().player()==loop_invite->member&&
              control.attached_checkpoint_transfer_peer_count(attachment.mark())==1&&
              control.attached_checkpoint_native_active_count(attachment.mark())==0&&
              control.sync_members().empty()&&control.is_ready()&&!ordinary_intruder.is_ready()&&
              !misdirected.checkpoint_transfer_selection()&&!loop_reader.is_ready());
        return 0;
    }

    Endpoint host,guest,other_guest;std::uint16_t port=47400;
    while(port<47440&&!host.listen_checkpoint_transfer(port,profile,872,"127.0.0.1",{host_credential,other_host_credential},true))++port;
    CHECK(port<47440&&host.publish_checkpoint_transfer(profile,campaign,base,content,immutable,source.mark()));
    CHECK(guest.connect_checkpoint_transfer(port,"127.0.0.1",world,true)&&other_guest.connect_checkpoint_transfer(port,"127.0.0.1",world,true));
    auto wait=[&](auto condition){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(7);
        while(std::chrono::steady_clock::now()<end){host.poll();guest.poll();other_guest.poll();if(condition())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}return false;};
    CHECK(wait([&]{return guest.checkpoint_transfer_selection()&&other_guest.checkpoint_transfer_selection();}));
    const auto selected=guest.checkpoint_transfer_selection();CHECK(selected&&!guest.checkpoint_transfer_offer()&&!guest.received_checkpoint_transfer());
    auto wrong=content;wrong[0]^=1;CHECK(!guest.authorize_checkpoint_transfer(*selected,wrong,guest_credential,true)&&!guest.received_checkpoint_transfer());
    const auto other_selected=other_guest.checkpoint_transfer_selection();CHECK(other_selected&&!ct::same(*selected,*other_selected));
    CHECK(guest.authorize_checkpoint_transfer(*selected,content,guest_credential,true)&&
          other_guest.authorize_checkpoint_transfer(*other_selected,content,other_guest_credential,true));
    CHECK(wait([&]{return guest.received_checkpoint_transfer()&&other_guest.received_checkpoint_transfer();}));
    const auto original_complete=guest.received_checkpoint_transfer();CHECK(original_complete&&original_complete->live()&&original_complete->member().player()==invitation->member&&
        ct::verify_image(original_complete->offer(),*original_complete->image(),original_complete->digest())&&*original_complete->image()==image&&original_complete->content_digest()==content);
    CHECK(!host.ready()&&!host.id()&&!host.is_ready()&&!guest.ready()&&!guest.id()&&!guest.is_ready()&&host.sync_members().empty());
    CHECK(!guest.request_observer_control(original_complete->offer())&&!host.enable_native_guest_actor_host());
    CHECK(guest.checkpoint_transfer_selection()&&ct::same(*selected,*guest.checkpoint_transfer_selection()));
    // A verified image is not a native static owner or a host approval.
    CHECK(host.checkpoint_native_guest_requests().empty()&&!guest.checkpoint_native_guest_receipt()&&
          host.checkpoint_native_host_receipts().empty());
    lifetime::Owner actual_install,host_member_owner,other_install,other_host_owner;
    const auto other_complete=other_guest.received_checkpoint_transfer();CHECK(other_complete);
    lifetime::Owner route_owner;
    CHECK(!guest.reserve_checkpoint_native_load(*original_complete,{},true)&&
          !guest.reserve_checkpoint_native_load(*other_complete,route_owner.mark(),true)&&
          !guest.reserve_checkpoint_native_load(*original_complete,route_owner.mark(),false));
    CHECK(guest.reserve_checkpoint_native_load(*original_complete,route_owner.mark(),true)&&
          !guest.reserve_checkpoint_native_load(*original_complete,route_owner.mark(),true));
    CHECK(wait([&]{return guest.checkpoint_native_load_reservation().has_value();}));
    const auto reserved=guest.checkpoint_native_load_reservation();
    CHECK(reserved&&reserved->live()&&reserved->owner_lifetime().same(route_owner.mark())&&
          bootstrap::same(reserved->offer(),original_complete->offer())&&reserved->digest()==original_complete->digest()&&
          observer_action::same(reserved->member(),original_complete->member())&&original_complete->live());
    CHECK(!other_guest.begin_checkpoint_native_load(*reserved,true)&&!guest.begin_checkpoint_native_load(*reserved,false)&&
          !guest.resume_checkpoint_native_load(*reserved,actual_install.mark(),true));
    CHECK(guest.begin_checkpoint_native_load(*reserved,true)&&!original_complete->live()&&
          !guest.received_checkpoint_transfer()&&!guest.begin_checkpoint_native_load(*reserved,true)&&
          !guest.prepare_checkpoint_native_guest(*original_complete,actual_install.mark(),true));
    // Simulate an actual owner thread blocked in stock map/texture loading.
    // Only the host and unrelated guest process network events. The ordinary
    // 2.5s proof expires; it must never be refreshed by queued old pulses.
    const auto stalled_until=std::chrono::steady_clock::now()+std::chrono::milliseconds(ct::proof_ms+500);
    while(std::chrono::steady_clock::now()<stalled_until){
        host.poll();other_guest.poll();std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(guest.active()&&reserved->live()&&!original_complete->live()&&!guest.received_checkpoint_transfer()&&
          other_complete->live()&&host.checkpoint_native_guest_requests().empty()&&
          guest.checkpoint_transfer_selection()&&ct::same(*selected,*guest.checkpoint_transfer_selection()));
    const auto still_reserved=guest.checkpoint_native_load_reservation();
    CHECK(still_reserved&&still_reserved->same(*reserved));
    CHECK(!guest.resume_checkpoint_native_load(*reserved,route_owner.mark(),true)&&
          !other_guest.resume_checkpoint_native_load(*reserved,other_install.mark(),true)&&
          !guest.resume_checkpoint_native_load(*reserved,actual_install.mark(),false));
    CHECK(guest.resume_checkpoint_native_load(*reserved,actual_install.mark(),true)&&!guest.received_checkpoint_transfer()&&
          !guest.resume_checkpoint_native_load(*reserved,actual_install.mark(),true));
    CHECK(wait([&]{return guest.received_checkpoint_transfer().has_value();}));
    const auto complete=guest.received_checkpoint_transfer();
    CHECK(complete&&complete->live()&&!original_complete->live()&&!reserved->live()&&
          !guest.checkpoint_native_load_reservation()&&bootstrap::same(complete->offer(),original_complete->offer())&&
          complete->image()==original_complete->image()&&complete->digest()==original_complete->digest()&&
          observer_action::same(complete->member(),original_complete->member()));
    CHECK(!guest.reserve_checkpoint_native_load(*complete,route_owner.mark(),true)&&
          !guest.prepare_checkpoint_native_guest(*complete,other_install.mark(),true));

    CHECK(!guest.prepare_checkpoint_native_guest(*complete,{},true)&&
          !guest.prepare_checkpoint_native_guest(*complete,actual_install.mark(),false));
    CHECK(!other_guest.prepare_checkpoint_native_guest(*complete,other_install.mark(),true));
    CHECK(guest.prepare_checkpoint_native_guest(*complete,actual_install.mark(),true)&&
          !guest.prepare_checkpoint_native_guest(*complete,actual_install.mark(),true)&&
          other_guest.prepare_checkpoint_native_guest(*other_complete,other_install.mark(),true));
    CHECK(wait([&]{return host.checkpoint_native_guest_requests().size()==2;}));
    const auto requests=host.checkpoint_native_guest_requests();
    const auto request=requests[requests.front().member().player()==invitation->member?0:1];
    const auto other_request=requests[requests.front().member().player()==invitation->member?1:0];
    CHECK(other_request.live()&&other_request.member().player()==other_invitation->member&&
          !other_request.link_lifetime().same(request.link_lifetime()));
    CHECK(request.live()&&request.member().player()==invitation->member&&bootstrap::same(request.offer(),complete->offer())&&
          request.digest()==complete->digest()&&request.content_digest()==complete->content_digest());
    CHECK(!host.approve_checkpoint_native_guest(request,{},true)&&!host.approve_checkpoint_native_guest(request,source.mark(),true)&&
          !host.approve_checkpoint_native_guest(request,request.link_lifetime(),true)&&
          !host.approve_checkpoint_native_guest(request,host_member_owner.mark(),false));
    CHECK(!guest.checkpoint_native_guest_receipt()&&host.checkpoint_native_host_receipts().empty());
    CHECK(host.approve_checkpoint_native_guest(request,host_member_owner.mark(),true)&&!request.live()&&
          !host.approve_checkpoint_native_guest(request,host_member_owner.mark(),true)&&
          host.checkpoint_native_guest_requests().size()==1&&host.checkpoint_native_host_receipts().empty());
    CHECK(!host.approve_checkpoint_native_guest(other_request,host_member_owner.mark(),true)&&
          host.approve_checkpoint_native_guest(other_request,other_host_owner.mark(),true)&&!other_request.live());
    CHECK(wait([&]{return guest.checkpoint_native_guest_receipt()&&other_guest.checkpoint_native_guest_receipt()&&host.checkpoint_native_host_receipts().size()==2;}));
    const auto receipts=host.checkpoint_native_host_receipts();
    const auto guest_receipt=guest.checkpoint_native_guest_receipt();
    const auto host_receipt=receipts[receipts.front().member().player()==invitation->member?0:1];
    const auto other_receipt=receipts[receipts.front().member().player()==invitation->member?1:0];
    const auto other_guest_receipt=other_guest.checkpoint_native_guest_receipt();
    CHECK(other_receipt.live()&&other_guest_receipt&&other_guest_receipt->live()&&
          other_receipt.member().player()==other_invitation->member&&other_receipt.owner_lifetime().same(other_host_owner.mark())&&
          other_guest_receipt->install_lifetime().same(other_install.mark()));
    CHECK(guest_receipt&&guest_receipt->live()&&host_receipt.live()&&
          guest_receipt->side()==ct::NativeSide::guest&&host_receipt.side()==ct::NativeSide::host&&
          guest_receipt->request_serial()==request.request_serial()&&host_receipt.request_serial()==request.request_serial()&&
          observer_action::same(guest_receipt->member(),host_receipt.member())&&
          guest_receipt->install_lifetime().same(actual_install.mark())&&host_receipt.owner_lifetime().same(host_member_owner.mark()));
    CHECK(!host.ready()&&!host.id()&&!host.is_ready()&&!guest.ready()&&!guest.id()&&!guest.is_ready()&&host.sync_members().empty());
    CHECK(!guest.request_observer_control(complete->offer())&&!host.enable_native_guest_actor_host());
    // The local native owner is independent of the still-live source file.
    host_member_owner.retire();CHECK(!host_receipt.live()&&host.checkpoint_native_host_receipts().size()==1&&other_receipt.live());
    CHECK(wait([&]{return (!guest.active()||!guest_receipt->live())&&other_guest.checkpoint_native_guest_receipt();}));
    CHECK(!guest.checkpoint_native_guest_receipt()&&other_receipt.live()&&other_guest_receipt->live());
    source.retire();CHECK(!other_receipt.live()&&host.checkpoint_native_host_receipts().empty());
    CHECK(wait([&]{return (!guest.active()||!complete->live())&&(!other_guest.active()||!other_complete->live());}));
    CHECK(!guest.received_checkpoint_transfer()&&!complete->live()&&!other_guest.received_checkpoint_transfer()&&!other_complete->live());
    host.close(); // prior dedicated reader claims are retired
    // Native launcherless ordinary host: one actual ready Session and
    // an independent authenticated ENet listener on the SAME Endpoint.
    Endpoint primary,normal,reader,legacy_probe;
    lifetime::Owner attachment_owner,attached_source,wrong_owner,attached_install,attached_member;
    std::uint16_t primary_port=47500,secondary_port=delayed_role?static_cast<std::uint16_t>(fixed_secondary):47550,probe_port=47600;
    while(primary_port<47540&&!primary.listen(primary_port,profile))++primary_port;
    CHECK(primary_port<47540&&!primary.attach_checkpoint_transfer_listener(secondary_port,profile,campaign,base,901,
        "127.0.0.1",{host_credential},attachment_owner.mark(),true)&&primary.ready());
    CHECK(primary.checkpoint_native_no_guests()); // actual solo ordinary host, not a synthetic zero-guest vote
    while(probe_port<47640&&!legacy_probe.listen_dropin(probe_port,profile,902))++probe_port;
    CHECK(probe_port<47640&&legacy_probe.ready()&&
          !legacy_probe.attach_checkpoint_transfer_listener(secondary_port,profile,campaign,base,903,"127.0.0.1",
              {host_credential},attachment_owner.mark(),true)); // legacy path must have actual published native snapshot
    legacy_probe.close();
    CHECK(normal.connect(primary_port,profile));
    auto primary_wait=[&](auto condition){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(7);
        while(std::chrono::steady_clock::now()<end){
            primary.poll();for(const auto& message:normal.poll())if(message.kind==Kind::welcome)normal.ready();
            reader.poll();if(condition())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }return false;};
    CHECK(primary_wait([&]{return normal.is_ready()&&primary.sync_members().size()==1;}));
    CHECK(!primary.checkpoint_native_no_guests()&&!normal.checkpoint_native_no_guests());
    const auto normal_id=normal.id();const auto primary_world=primary.ground_generation();
    CHECK(primary.id()==1&&primary.is_ready()&&primary_world&&normal_id>1);
    auto wrong_profile=profile;wrong_profile.adapter="openxray16:jupiter";
    CHECK(!primary.attach_checkpoint_transfer_listener(secondary_port,wrong_profile,campaign,base,905,"127.0.0.1",
          {host_credential},attachment_owner.mark(),true));
    if(delayed_role){
        CHECK(primary.attach_checkpoint_transfer_listener(secondary_port,profile,campaign,base,906,
              "127.0.0.1",{host_credential},attachment_owner.mark(),true));
    }else{
        while(secondary_port<47590&&!primary.attach_checkpoint_transfer_listener(secondary_port,profile,campaign,base,906,
              "127.0.0.1",{host_credential},attachment_owner.mark(),true))++secondary_port;
    }
    CHECK((delayed_role||secondary_port<47590)&&primary.attached_checkpoint_transfer_listener(attachment_owner.mark())&&
          !primary.attached_checkpoint_transfer_listener(wrong_owner.mark())&&
          !primary.stop_attached_checkpoint_transfer_listener(wrong_owner.mark())&&
          !primary.pump_attached_checkpoint_transfer_listener(wrong_owner.mark())&&
          !primary.publish_checkpoint_transfer(profile,campaign,base,content,immutable,attached_source.mark()));
    CHECK(primary.publish_attached_checkpoint_transfer(attachment_owner.mark(),profile,campaign,base,content,immutable,attached_source.mark())&&
          !primary.publish_attached_checkpoint_transfer(wrong_owner.mark(),profile,campaign,base,content,immutable,attached_source.mark()));
    if(delayed_role)CHECK(reader.connect_checkpoint_transfer(static_cast<std::uint16_t>(relay_port),"127.0.0.1",world,true));
    else CHECK(reader.connect_checkpoint_transfer(secondary_port,"127.0.0.1",world,true));
    // Menu-only pump has no call to the primary Session poll.
    auto attached_wait=[&](auto condition){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(7);
        while(std::chrono::steady_clock::now()<end){
            if(!primary.pump_attached_checkpoint_transfer_listener(attachment_owner.mark()))return false;
            reader.poll();if(condition())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }return false;};
    CHECK(attached_wait([&]{return reader.checkpoint_transfer_selection().has_value();}));
    const auto attached_offer=reader.checkpoint_transfer_selection();
    CHECK(attached_offer&&reader.authorize_checkpoint_transfer(*attached_offer,content,guest_credential,true)&&
          attached_wait([&]{return reader.received_checkpoint_transfer().has_value();}));
    const auto attached_complete=reader.received_checkpoint_transfer();
    CHECK(attached_complete&&attached_complete->live()&&primary.attached_checkpoint_transfer_peer_count(attachment_owner.mark())==1&&
          primary.sync_members()==std::vector<std::uint64_t>{normal_id}&&primary.ground_generation()==primary_world&&
          primary.id()==1&&primary.is_ready()&&!reader.id()&&!reader.is_ready()&&!primary.enable_observer_control_host()&&
          !reader.request_observer_control(attached_complete->offer()));
    CHECK(reader.prepare_checkpoint_native_guest(*attached_complete,attached_install.mark(),true)&&
          attached_wait([&]{return primary.checkpoint_native_guest_requests().size()==1;}));
    const auto attached_request=primary.checkpoint_native_guest_requests().front();
    CHECK(attached_request.live()&&!primary.prepare_checkpoint_native_link(attached_request,attached_source.mark(),true)&&
          primary.checkpoint_native_pending_links().size==0&&
          !primary.approve_checkpoint_native_guest(attached_request,attached_member.mark(),true));
    // Actual canonical host observations, not an empty/fabricated live Offer.
    EnvironmentState sky;sky.level=base.level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    AgentState npc;npc.id=71;npc.story=19;npc.section=9;npc.level=base.level;npc.health=1000;npc.name="Guide";
    JournalBook journal;journal.rows.push_back({{17,66,0},0,QuestPhase::active,true,"Meet Guide","Speak at camp"});
    CHECK(primary.observe_environment(sky)&&primary.observe_journal(journal)&&primary.observe_agent(npc)&&
          primary.publish_agent_scan(true,{{npc.id,npc.life}}));
    CHECK(!primary.prepare_checkpoint_native_link(attached_request,wrong_owner.mark(),true)&&
          !primary.prepare_checkpoint_native_link(attached_request,attached_source.mark(),false)&&
          primary.prepare_checkpoint_native_link(attached_request,attached_source.mark(),true)&&
          primary.prepare_checkpoint_native_link(attached_request,attached_source.mark(),true)&&
          primary.checkpoint_native_pending_links().size==0);
    CHECK(attached_wait([&]{return primary.checkpoint_native_pending_links().size==1&&reader.checkpoint_native_live_offer();}));
    const auto links=primary.checkpoint_native_pending_links();const auto live=reader.checkpoint_native_live_offer();
    CHECK(live&&live->basis==bootstrap::Basis::live_after_save&&live->agents==1&&live->quests==1&&
          bootstrap::same(*live,links.members[0].offer)&&links.members[0].socket.same(attached_request.link_lifetime())&&
          !(live->token==attached_request.offer().token));
    // Test-only Book bodies. The Endpoint cannot mint the independent body
    // receipt and cannot replace one real Book lease with another.
    struct PendingBody{};
    observer_control::Book<PendingBody> book,wrong_book;int server,scene,story;
    const observer_control::Scope scope{&server,&scene,&story,base.epoch,primary_world,base.level};
    auto construct=[](const auto&){return std::make_unique<PendingBody>();};
    CHECK(book.sync(scope,links,construct)==1&&wrong_book.sync(scope,links,construct)==1);
    const auto lease=book.lease(live->token),wrong_lease=wrong_book.lease(live->token);
    CHECK(lease&&wrong_lease&&!primary.checkpoint_native_member_binding(*lease,attached_source.mark())&&
          !primary.arm_checkpoint_native_pending_control(attached_request,*lease,wrong_owner.mark(),true)&&
          primary.arm_checkpoint_native_pending_control(attached_request,*lease,attached_source.mark(),true)&&
          primary.arm_checkpoint_native_pending_control(attached_request,*lease,attached_source.mark(),true)&&
          !primary.arm_checkpoint_native_pending_control(attached_request,*wrong_lease,attached_source.mark(),true)&&
          primary.checkpoint_native_pending_control_current(attached_request,*lease,attached_source.mark()));
    const auto member=primary.checkpoint_native_member_binding(*lease,attached_source.mark());
    const companion_input::BodyPose stationary{{120,0,350},0,1000};
    CHECK(!reader.checkpoint_native_pending_feedback_view()&&
          !primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,0)&&
          !primary.publish_checkpoint_native_pending_feedback(attached_request,*wrong_lease,attached_source.mark(),stationary,0)&&
          !primary.publish_checkpoint_native_pending_feedback(attached_request,*lease,wrong_owner.mark(),stationary,0));
    CHECK(primary.publish_checkpoint_native_pending_feedback(attached_request,*lease,attached_source.mark(),stationary,0)&&
          !primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,0));
    CHECK(attached_wait([&]{return reader.checkpoint_native_pending_feedback_view()&&
        primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,0);}));
    auto different=stationary;++different.position[0];
    CHECK(!primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),different,0)&&
          !primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,1));
    // A slow loading frame on either side: the guest reads the next sample
    // later than source_ttl. Its answer must still confirm the same spot.
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    const auto before_slow=primary.checkpoint_native_pending_ack_status(*lease).sent;
    CHECK(primary.publish_checkpoint_native_pending_feedback(attached_request,*lease,attached_source.mark(),stationary,0));
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    CHECK(attached_wait([&]{return primary.checkpoint_native_pending_ack_status(*lease).accepted>before_slow;}));
    CHECK(primary.checkpoint_native_pending_ack_status(*lease).answer_ms>=1000&&
          primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,0));
    CHECK(member&&observer_action::same(*member,attached_request.member())&&
          !primary.approve_checkpoint_native_guest(attached_request,attachment_owner.mark(),true)&&
          !primary.approve_checkpoint_native_guest(attached_request,attached_member.mark(),true));
    // Actual private Registry Evidence, in a source fixture only. Pending
    // seed HP is not the restored independent actor HP.
    native_guest::Registry actual_registry;auto restored=stationary;restored.health=876;
    CHECK(primary.native_guest_actor_binding(*lease)&&
          primary.publish_guest_actor(actual_registry.descriptor(*lease,*member,restored)));
    CHECK(attached_wait([&]{return reader.checkpoint_native_actor_view()&&reader.checkpoint_native_game_view();}));
    CHECK(reader.checkpoint_native_actor_view()->body.health==876&&!primary.native_guest_role_current(*lease));
    // The local frontend resource factory may take longer than either
    // normal proof TTL. Reserve ONLY this exact actual native context,
    // retire its ordinary proofs and demand a new owner-frame nonce reply.
    CHECK(!reader.reserve_checkpoint_native_context({},true)&&
          !reader.reserve_checkpoint_native_context(attached_install.mark(),false)&&
          reader.reserve_checkpoint_native_context(attached_install.mark(),true));
    auto publish_descriptor=[&]{return primary.publish_guest_actor(actual_registry.descriptor(*lease,*member,restored));};
    CHECK(attached_wait([&]{(void)publish_descriptor();return reader.checkpoint_native_context_reservation().has_value();}));
    const auto context_res=reader.checkpoint_native_context_reservation();
    CHECK(context_res&&context_res->live()&&context_res->scene_lifetime().same(attached_install.mark())&&
          context_res->actor().body.health==876&&bootstrap::same(context_res->live_offer(),*live)&&
          reader.checkpoint_native_actor_view()&&!reader.begin_checkpoint_native_context(*context_res,false));
    CHECK(reader.begin_checkpoint_native_context(*context_res,true)&&!reader.received_checkpoint_transfer()&&
          !reader.checkpoint_native_actor_view()&&!reader.checkpoint_native_game_view()&&!attached_complete->live()&&
          !reader.request_checkpoint_native_role({}));
    const auto slow_frontend=std::chrono::steady_clock::now()+std::chrono::milliseconds(ct::proof_ms+500);
    while(std::chrono::steady_clock::now()<slow_frontend){
        CHECK(primary.pump_attached_checkpoint_transfer_listener(attachment_owner.mark()));
        (void)publish_descriptor();std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    const auto held_context=reader.checkpoint_native_context_reservation();
    CHECK(held_context&&held_context->same(*context_res)&&reader.checkpoint_native_live_offer()&&
          !reader.received_checkpoint_transfer()&&!reader.checkpoint_native_actor_view()&&context_res->live()&&
          primary.checkpoint_native_context_hold_current(*lease,attached_source.mark())&&
          !primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,0));
    CHECK(!reader.resume_checkpoint_native_context(*context_res,false)&&
          reader.resume_checkpoint_native_context(*context_res,true)&&!reader.received_checkpoint_transfer());
    // ENet polling alone cannot mint the post-load actor pair.
    primary.pump_attached_checkpoint_transfer_listener(attachment_owner.mark());reader.poll();
    CHECK(!reader.checkpoint_native_actor_view()&&!reader.received_checkpoint_transfer());
    CHECK(attached_wait([&]{(void)publish_descriptor();return reader.received_checkpoint_transfer()&&reader.checkpoint_native_actor_view()&&reader.checkpoint_native_game_view();}));
    const auto fresh_context=reader.checkpoint_native_actor_view();const auto fresh_clock=reader.checkpoint_native_game_view();
    const auto refreshed_complete=reader.received_checkpoint_transfer();
    CHECK(fresh_context&&fresh_clock&&fresh_context->sequence>context_res->actor().sequence&&
          fresh_clock->sequence>context_res->game().sequence&&!context_res->live()&&!attached_complete->live()&&
          !reader.checkpoint_native_context_reservation()&&refreshed_complete&&refreshed_complete->live()&&
          primary.checkpoint_native_context_hold_current(*lease,attached_source.mark()));
    lifetime::Owner local_actor,local_game;
    const native_guest_role::LocalSource source_local{attached_install.mark(),local_actor.mark(),local_game.mark(),reader.checkpoint_native_live_link_lifetime()};
    CHECK(source_local.alive()&&!reader.request_checkpoint_native_role({})&&!reader.request_checkpoint_native_role(source_local));
    // The genuine new descriptor proof is not a new stationary Book ACK.
    // Keep the existing actual owner through a delayed local collision
    // witness; neither stale ACK nor early role request may release it.
    CHECK(attached_wait([&]{(void)publish_descriptor();return primary.checkpoint_native_context_feedback_due(*lease,attached_source.mark());}));
    const auto delayed_stationary=std::chrono::steady_clock::now()+std::chrono::milliseconds(200);
    while(std::chrono::steady_clock::now()<delayed_stationary){
        CHECK(primary.pump_attached_checkpoint_transfer_listener(attachment_owner.mark()));reader.poll();
        (void)publish_descriptor();CHECK(primary.checkpoint_native_context_hold_current(*lease,attached_source.mark())&&
            !primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,0)&&
            !reader.checkpoint_native_pending_feedback_view()&&!reader.request_checkpoint_native_role(source_local));
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(primary.publish_checkpoint_native_pending_feedback(attached_request,*lease,attached_source.mark(),stationary,0));
    CHECK(attached_wait([&]{(void)publish_descriptor();return reader.checkpoint_native_pending_feedback_view()&&
        primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,0)&&
        !primary.checkpoint_native_context_hold_current(*lease,attached_source.mark());}));
    const auto interest_at=std::chrono::steady_clock::now();
    const auto interest_actor=reader.checkpoint_native_actor_view();const auto interest_game=reader.checkpoint_native_game_view();
    CHECK(interest_actor&&interest_game);
    const auto issued_interest=native_guest_role::scope(*interest_actor,*interest_game);CHECK(issued_interest);
    CHECK(!primary.checkpoint_native_context_feedback_due(*lease,attached_source.mark())&&reader.request_checkpoint_native_role(source_local));
    CHECK(attached_wait([&]{if(delayed_role)(void)publish_descriptor();return primary.native_guest_role_request(*lease).has_value();}));
    const auto role_request=primary.native_guest_role_request(*lease);
    if(delayed_role){
        CHECK(role_request&&native_guest_motion::exact_scope(*role_request,*issued_interest)&&
            std::chrono::steady_clock::now()-interest_at>=remote_native_motion::source_ttl&&
            !primary.native_guest_role_current(*lease)&&!reader.checkpoint_native_guest_receipt());
        CHECK(attached_wait([&]{(void)publish_descriptor();const auto current=reader.checkpoint_native_actor_view();
            return current&&current->sequence>role_request->actor_sequence;}));
        std::cout<<"CHECKPOINT_DELAYED_ROLE_INTEREST_OK genuine old intent, fresh descriptor, no premature role\n";
    }
    // Separate fixture variant: real same-link pending role intent + actual
    // local trial owner, signed notice/echo before any stock writer. This
    // fixture does not mint checkpoint bytes or enroll a real CoP member.
    if(delayed_role||(argc==2&&std::string_view(argv[1])=="--late-first")){
        lifetime::Owner actual_trial;const auto minimum=base.generation+1;
        CHECK(role_request&&!primary.request_checkpoint_native_late_first(attached_request,*lease,*role_request,attached_source.mark(),minimum)&&
              !primary.request_checkpoint_native_late_first(attached_request,*lease,*role_request,actual_trial.mark(),base.generation)&&
              !primary.request_checkpoint_native_late_first(attached_request,*wrong_lease,*role_request,actual_trial.mark(),minimum));
        CHECK(primary.request_checkpoint_native_late_first(attached_request,*lease,*role_request,actual_trial.mark(),minimum)&&
              !primary.checkpoint_native_late_first_ready(attached_request,*lease,*role_request,actual_trial.mark(),minimum));
        CHECK(attached_wait([&]{(void)publish_descriptor();return reader.checkpoint_native_late_first_view(source_local).has_value();}));
        const auto notice=reader.checkpoint_native_late_first_view(source_local);
        CHECK(notice&&notice->live()&&bootstrap::same(notice->offer(),attached_request.offer())&&
              observer_action::same(notice->member(),attached_request.member())&&notice->minimum_generation()==minimum&&
              native_guest_motion::exact_scope(notice->scope(),*role_request)&&
              !primary.checkpoint_native_late_first_ready(attached_request,*lease,*role_request,actual_trial.mark(),minimum)&&
              !reader.acknowledge_checkpoint_native_late_first({},*notice));
        // A real notice alone can never retire the old link and strand a
        // provisional member before its exact local invitation is durable.
        CHECK(!reader.acknowledge_checkpoint_native_late_first(source_local,*notice)&&
              !reader.persist_checkpoint_transfer_member(false));
        CHECK(reader.persist_checkpoint_transfer_member(true)&&
              ra::load(ra::Role::guest,profile,campaign,invitation->member,true));
        CHECK(reader.acknowledge_checkpoint_native_late_first(source_local,*notice)&&!reader.acknowledge_checkpoint_native_late_first(source_local,*notice));
        CHECK(attached_wait([&]{(void)publish_descriptor();return primary.checkpoint_native_late_first_ready(attached_request,*lease,*role_request,actual_trial.mark(),minimum);}));
        CHECK(!primary.checkpoint_native_late_first_ready(attached_request,*lease,*role_request,actual_trial.mark(),minimum+1)&&
              !primary.publish_native_solved_body(actual_registry.solved(*lease,*member,restored))&&
              !primary.approve_checkpoint_native_guest(attached_request,actual_registry.role_lifetime(),true)&&
              !reader.checkpoint_native_guest_receipt()&&!reader.is_ready());
        // A retired actual trial cannot authorize the planned local writer.
        actual_trial.retire();CHECK(!primary.checkpoint_native_late_first_ready(attached_request,*lease,*role_request,actual_trial.mark(),minimum));
        CHECK(primary_wait([&]{return !reader.active()||!notice->live();}));
        std::cout<<"CHECKPOINT_NATIVE_LATE_FIRST_OK exact nonce echo, old source never admitted\n";return 0;
    }
    CHECK(role_request&&primary.publish_native_solved_body(actual_registry.solved(*lease,*member,restored))&&
          primary.native_solved_body_published(*lease)&&primary.publish_native_guest_role(actual_registry.role(*lease,*member,*role_request)));
    CHECK(attached_wait([&]{return reader.checkpoint_native_role_view(source_local)&&reader.checkpoint_native_solved_body_view(source_local);}));
    const auto initial_role=reader.checkpoint_native_role_view(source_local);
    const auto initial_solved=reader.checkpoint_native_solved_body_view(source_local);
    CHECK(initial_role&&initial_solved&&reader.checkpoint_native_actor_view(initial_role->scope)&&reader.checkpoint_native_game_view(initial_role->scope)&&
          !primary.native_guest_role_current(*lease)&&!primary.approve_checkpoint_native_guest(attached_request,actual_registry.role_lifetime(),true));
    auto wrong_solved=*initial_solved;wrong_solved.sample->pitch=1;
    CHECK(!reader.acknowledge_checkpoint_native_role(source_local,*initial_role,wrong_solved)&&
          !reader.acknowledge_checkpoint_native_role(source_local,*initial_role,*initial_solved)&&
          !reader.persist_checkpoint_transfer_member(false));
    CHECK(reader.persist_checkpoint_transfer_member(true)&&
          ra::load(ra::Role::guest,profile,campaign,invitation->member,true));
    CHECK(!reader.acknowledge_checkpoint_native_role(source_local,*initial_role,wrong_solved)&&
          reader.acknowledge_checkpoint_native_role(source_local,*initial_role,*initial_solved));
    CHECK(attached_wait([&]{return primary.native_guest_role_current(*lease).has_value();}));
    CHECK(!primary.approve_checkpoint_native_guest(attached_request,attached_member.mark(),true)&&
          primary.approve_checkpoint_native_guest(attached_request,actual_registry.role_lifetime(),true)&&
          attached_wait([&]{return primary.checkpoint_native_host_receipts().size()==1&&reader.checkpoint_native_guest_receipt();}));
    CHECK(!attached_request.live()&&!primary.checkpoint_native_pending_control_current(attached_request,*lease,attached_source.mark())&&
          !primary.checkpoint_native_pending_feedback_current(attached_request,*lease,attached_source.mark(),stationary,0)&&
          primary.checkpoint_native_member_binding(*lease,attached_source.mark())&&primary.checkpoint_native_pending_links().size==1);
    const auto attached_receipt=primary.checkpoint_native_host_receipts().front();
    CHECK(attached_receipt.live()&&primary.sync_members()==std::vector<std::uint64_t>{normal_id});
    // The existing real Registry publish sequence, without ever calling a
    // separate OR publisher from this fixture, drives the authenticated
    // feedback lane only after both native role and NativeReceipt exist.
    const auto approval=reader.checkpoint_native_guest_receipt();
    if(pre_or_reconnect){
        // A genuine old locally acknowledged native role may be retired by
        // a new host writer BEFORE the guest ever subscribes to OR. The
        // successor fixture provides genuinely different immutable bytes;
        // it does not pretend to run the stock ALife save machinery.
        CHECK(approval&&approval->live()&&!reader.checkpoint_native_motion_view(source_local));
        CHECK(primary.stop_attached_checkpoint_transfer_listener(attachment_owner.mark())&&!attached_receipt.live());
        CHECK(primary_wait([&]{return !reader.active()&&!approval->live();}));
        // Recreate the local credential from the protected vault, not the
        // original in-memory invitation or old native socket/receipt.
        auto saved_credential=ra::load(ra::Role::guest,profile,campaign,invitation->member,true);
        CHECK(saved_credential&&saved_credential->durable());
        auto changed_image=std::make_shared<Bytes>(image);changed_image->back()^=1;
        std::shared_ptr<const Bytes> successor_image=changed_image;changed_image.reset();
        auto successor=base;++successor.generation;successor.receipt=ct::fingerprint(successor_image->data(),successor_image->size());
        CHECK(bootstrap::newer(successor,base));
        lifetime::Owner successor_listener,successor_source;
        CHECK(primary.attach_checkpoint_transfer_listener(secondary_port,profile,campaign,successor,907,
              "127.0.0.1",{host_credential},successor_listener.mark(),true)&&
              primary.publish_attached_checkpoint_transfer(successor_listener.mark(),profile,campaign,successor,
                  content,successor_image,successor_source.mark()));
        Endpoint returning;
        CHECK(returning.connect_checkpoint_transfer(secondary_port,"127.0.0.1",world,true));
        auto successor_wait=[&](auto condition){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(7);
            while(std::chrono::steady_clock::now()<end){
                if(!primary.pump_attached_checkpoint_transfer_listener(successor_listener.mark()))return false;
                returning.poll();if(condition())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }return false;};
        CHECK(successor_wait([&]{return returning.checkpoint_transfer_selection().has_value();}));
        const auto next_offer=returning.checkpoint_transfer_selection();
        CHECK(next_offer&&next_offer->offer.base==successor&&!(next_offer->offer.token==attached_offer->offer.token)&&
              returning.authorize_checkpoint_transfer(*next_offer,content,saved_credential,true)&&
              successor_wait([&]{return returning.received_checkpoint_transfer().has_value();}));
        const auto returned=returning.received_checkpoint_transfer();
        CHECK(returned&&returned->live()&&observer_action::same(returned->member(),attached_receipt.member())&&
              *returned->image()==*successor_image&&!returning.checkpoint_native_guest_receipt()&&
              !returning.ready()&&!returning.is_ready()&&primary.checkpoint_native_host_receipts().empty()&&
              !approval->live()&&!attached_receipt.live());
        std::cout<<"CHECKPOINT_PRE_OR_DURABLE_RECONNECT_OK exact saved member, fresh bytes/token, old role absent\n";
        return 0;
    }
    CHECK(approval&&reader.bind_checkpoint_native_motion_guest(*approval,*live,source_local,initial_role->scope));
    std::uint64_t step=12;
    auto native_tick=[&]{
        ++step;
        (void)primary.publish_guest_actor(actual_registry.descriptor(*lease,*member,restored));
        (void)primary.publish_native_solved_body(actual_registry.solved(*lease,*member,restored,step));
        if(const auto sent=primary.native_solved_body_published(*lease))
            (void)primary.publish_native_guest_role(actual_registry.role(*lease,*member,*role_request,sent->solved.step));
    };
    CHECK(attached_wait([&]{native_tick();return reader.checkpoint_native_motion_view(source_local).has_value();}));
    const auto first_or=reader.checkpoint_native_motion_view(source_local);
    CHECK(first_or&&first_or->grant.sequence>initial_role->sequence&&first_or->body.sequence>initial_solved->sequence&&
          first_or->body.solved.step>initial_solved->solved.step&&reader.checkpoint_native_actor_view(first_or->grant.scope)&&
          reader.checkpoint_native_game_view(first_or->grant.scope)&&reader.acknowledge_checkpoint_native_motion(source_local,*first_or));
    const native_guest_motion::Wish walk{{100,0,0,0},native_guest_motion::Pace::walk,false,false,false};
    CHECK(reader.submit_checkpoint_native_motion(source_local,walk));
    std::optional<native_guest_motion::AcceptedWish> accepted;
    CHECK(attached_wait([&]{native_tick();accepted=primary.take_native_guest_motion(*lease);return accepted.has_value();}));
    CHECK(accepted&&accepted->lease().same_lifetime(*lease)&&accepted->sample().frame.wish==walk&&
          native_guest_motion::exact_ack(accepted->sample().frame,first_or->grant));

    // Exercise a delayed signed install ACK on the actual faster OR lane.
    // While the guest does not service its ENet socket for 200ms, the real
    // host fixture keeps publishing newer exact solver samples. The older
    // valid ACK remains retained, never refreshed or replaced by a newer ID.
    CHECK(attached_wait([&]{native_tick();const auto next=reader.checkpoint_native_motion_view(source_local);
        return next&&next->grant.sequence>first_or->grant.sequence;}));
    const auto delayed_or=reader.checkpoint_native_motion_view(source_local);
    CHECK(delayed_or&&reader.acknowledge_checkpoint_native_motion(source_local,*delayed_or));
    const auto ack_delay=std::chrono::steady_clock::now()+std::chrono::milliseconds(200);
    while(std::chrono::steady_clock::now()<ack_delay){
        CHECK(primary.pump_attached_checkpoint_transfer_listener(attachment_owner.mark()));
        native_tick();std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(attached_wait([&]{native_tick();const auto ack=primary.native_guest_role_current(*lease);
        const auto next=reader.checkpoint_native_motion_view(source_local);
        return ack&&next&&ack->sequence==delayed_or->grant.sequence&&
            native_guest_motion::exact_scope(ack->scope,delayed_or->grant.scope)&&ack->solved==delayed_or->grant.solved&&
            next->grant.sequence>delayed_or->grant.sequence;}));
    const auto continued_or=reader.checkpoint_native_motion_view(source_local);
    CHECK(continued_or&&reader.acknowledge_checkpoint_native_motion(source_local,*continued_or)&&
          attached_receipt.live()&&primary.active()&&reader.active());

    // Actual authenticated OG subscription and complete host name/party
    // projection are available on the exact native role even before any OY
    // NPC subscription or roster receipt. This fixture has only one native
    // guest, so no additional mock companion body is manufactured.
    if(argc==2&&std::string_view(argv[1])=="--og-independent"){
        auto installed=continued_or->grant.sequence;
        CHECK(!reader.checkpoint_native_scene_view(source_local)&&!reader.checkpoint_native_party_view(source_local));
        auto tick=[&]{native_tick();if(const auto feedback=reader.checkpoint_native_motion_view(source_local)){
            if(feedback->grant.sequence>installed&&reader.acknowledge_checkpoint_native_motion(source_local,*feedback))installed=feedback->grant.sequence;
        }
            (void)reader.request_checkpoint_native_party(source_local,"Fixture Guest");
            primary.publish_checkpoint_native_party(true,{},model_id("actors/fixture"),"Fixture Host");
        };
        CHECK(attached_wait([&]{tick();return reader.checkpoint_native_party_view(source_local)!=nullptr;}));
        const auto party=reader.checkpoint_native_party_view(source_local);
        CHECK(party&&party->poses&&party->poses->frame.rows.empty()&&party->names&&
              party->names->nickname=="Fixture Guest"&&!reader.checkpoint_native_scene_view(source_local)&&
              !reader.checkpoint_native_party_view({}));
        local_actor.retire();CHECK(!reader.checkpoint_native_party_view(source_local));
        std::cout<<"CHECKPOINT_OG_INDEPENDENT_OK actual authenticated party receipt without OY scene, exact owner retirement\n";return 0;
    }

    // Existing standard active socket must outlive the redundant OT
    // admission role's TTL while actual owner samples + installed OR ACKs
    // continue. The old pre-admission getter is closed, no old role re-ACK.
    if(argc==2&&std::string_view(argv[1])=="--or-steady"){
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
        auto installed=continued_or->grant.sequence;
        while(std::chrono::steady_clock::now()<until){
            CHECK(primary.pump_attached_checkpoint_transfer_listener(attachment_owner.mark()));
            native_tick();reader.poll();
            CHECK(reader.active()&&reader.checkpoint_native_guest_receipt()&&attached_receipt.live()&&
                  !reader.checkpoint_native_role_view(source_local)&&!reader.checkpoint_native_solved_body_view(source_local));
            if(const auto next=reader.checkpoint_native_motion_view(source_local);next&&next->grant.sequence>installed){
                CHECK(reader.checkpoint_native_actor_view(next->grant.scope)&&reader.checkpoint_native_game_view(next->grant.scope)&&
                      reader.acknowledge_checkpoint_native_motion(source_local,*next));
                installed=next->grant.sequence;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        CHECK(installed>continued_or->grant.sequence+5&&reader.submit_checkpoint_native_motion(source_local,walk));
        CHECK(attached_wait([&]{native_tick();return primary.take_native_guest_motion(*lease).has_value();}));
        std::cout<<"CHECKPOINT_OR_STEADY_OK exact active receipt beyond redundant setup TTL\n";return 0;
    }

    // Actual attached native owner proof, separate authenticated typed OL
    // dialogue. Fixture provider is deterministic, not a retail CoP quest.
    namespace nd=native_guest_dialogue;
    std::uint32_t installed=continued_or->grant.sequence;unsigned calls=0;
    const nd::Contact guide{53,61,72,"Fixture guide"};
    auto dialogue_tick=[&]{native_tick();if(const auto feedback=reader.checkpoint_native_motion_view(source_local)){
        if(feedback->grant.sequence>installed&&reader.acknowledge_checkpoint_native_motion(source_local,*feedback))installed=feedback->grant.sequence;
    }(void)primary.enable_checkpoint_native_dialogue_host(attached_receipt,*lease);};
    // The fixture requests a definite successful choice; production also
    // permits a signed stale result during a crossing. Check actual host
    // and guest ACK alignment before this positive fixture performs a click.
    auto dialogue_aligned=[&]{
        const auto host_ack=primary.native_guest_role_current(*lease);
        const auto guest=reader.checkpoint_native_motion_view(source_local);
        return host_ack&&guest&&installed==guest->grant.sequence&&
            nd::same_ack(*host_ack,guest->grant);
    };
    auto submit_when_live=[&](nd::Verb verb,std::uint64_t token){
        return attached_wait([&]{dialogue_tick();return dialogue_aligned()&&reader.submit_checkpoint_native_dialogue(*approval,source_local,verb,token,0);});
    };
    CHECK(!reader.subscribe_checkpoint_native_dialogue(attached_receipt,source_local)&&
          !primary.enable_checkpoint_native_dialogue_host(attached_receipt,*wrong_lease));
    CHECK(attached_wait([&]{dialogue_tick();return reader.subscribe_checkpoint_native_dialogue(*approval,source_local);}));
    CHECK(attached_wait([&]{dialogue_tick();const auto value=reader.checkpoint_native_dialogue_view(*approval,source_local);
        return value&&value->status==nd::Status::idle;}));
    CHECK(submit_when_live(nd::Verb::begin,0)&&
          !reader.submit_checkpoint_native_dialogue(*approval,source_local,nd::Verb::begin,0,0));
    CHECK(attached_wait([&]{dialogue_tick();(void)primary.handle_checkpoint_native_dialogue(attached_receipt,*lease,[&](const nd::Accepted& intent){
        ++calls;if(intent.lease().same_lifetime(*lease)&&intent.request().verb==nd::Verb::begin)
            return nd::Outcome{nd::Status::offered,guide,765,{"Fixture choice"}};
        return nd::Outcome{nd::Status::denied};
    });const auto view=reader.checkpoint_native_dialogue_view(*approval,source_local);return view&&view->status==nd::Status::offered;}));
    CHECK(calls==1);
    // A reply may arrive before the next 100ms action window or during
    // grant handover. Pump the actual owner until a legitimate click succeeds;
    // a wrong token must remain ineligible on that very same tick.
    bool wrong_choice_accepted=false;
    CHECK(attached_wait([&]{dialogue_tick();if(!dialogue_aligned())return false;
        if(reader.submit_checkpoint_native_dialogue(*approval,source_local,nd::Verb::choose,766,0)){
            wrong_choice_accepted=true;return true;
        }
        return reader.submit_checkpoint_native_dialogue(*approval,source_local,nd::Verb::choose,765,0);
    })&&!wrong_choice_accepted);
    CHECK(attached_wait([&]{dialogue_tick();(void)primary.handle_checkpoint_native_dialogue(attached_receipt,*lease,[&](const nd::Accepted& intent){
        ++calls;if(intent.lease().same_lifetime(*lease)&&intent.request().verb==nd::Verb::choose&&intent.request().token==765&&intent.request().row==0)
            return nd::Outcome{nd::Status::committed,guide,0,{},"Fixture choice","Fixture response"};
        return nd::Outcome{nd::Status::denied};
    });const auto view=reader.checkpoint_native_dialogue_view(*approval,source_local);return view&&view->status==nd::Status::committed;}));
    const auto host_dialogue=primary.checkpoint_native_dialogue_current(attached_receipt,*lease);
    CHECK(calls==2&&host_dialogue&&host_dialogue->status==nd::Status::committed);
    const auto host_speech=primary.take_checkpoint_native_dialogue_host_events();
    CHECK(host_speech.size()==1&&host_speech.front().speaker==lease->peer()&&host_speech.front().committed);
    CHECK(attached_wait([&]{dialogue_tick();const auto lines=reader.take_checkpoint_native_dialogue_events(*approval,source_local);
        return lines.size()==1&&lines.front().contact==guide&&lines.front().selected=="Fixture choice";}));
    CHECK(!primary.handle_checkpoint_native_dialogue(attached_receipt,*lease,[&](const nd::Accepted&){++calls;return nd::Outcome{nd::Status::recovery};})&&calls==2);

    // An actual native provider can defer only the originally consumed
    // exact offered choice. There is no signed pending receipt or second
    // callback; eventual immutable actual completion is delivered once.
    CHECK(submit_when_live(nd::Verb::begin,0));
    CHECK(attached_wait([&]{dialogue_tick();(void)primary.handle_checkpoint_native_dialogue(attached_receipt,*lease,[&](const nd::Accepted& intent){
        ++calls;if(intent.request().verb==nd::Verb::begin)return nd::Outcome{nd::Status::offered,guide,766,{"Fixture payment"}};
        return nd::Outcome{nd::Status::denied};
    });const auto view=reader.checkpoint_native_dialogue_view(*approval,source_local);return view&&view->token==766;}));
    CHECK(submit_when_live(nd::Verb::choose,766));
    CHECK(attached_wait([&]{dialogue_tick();(void)primary.handle_checkpoint_native_dialogue(attached_receipt,*lease,[&](const nd::Accepted& intent){
        ++calls;if(intent.request().verb==nd::Verb::choose&&intent.request().token==766)return nd::Outcome{nd::Status::pending};
        return nd::Outcome{nd::Status::denied};
    });return primary.checkpoint_native_dialogue_deferred(attached_receipt,*lease).has_value();}));
    const auto deferred=primary.checkpoint_native_dialogue_deferred(attached_receipt,*lease);
    CHECK(deferred&&calls==4&&primary.checkpoint_native_dialogue_retained(attached_receipt,*lease,*deferred)&&
          !primary.checkpoint_native_dialogue_deferred(attached_receipt,*wrong_lease)&&
          !reader.submit_checkpoint_native_dialogue(*approval,source_local,nd::Verb::choose,766,0)&&
          !primary.handle_checkpoint_native_dialogue(attached_receipt,*lease,[&](const nd::Accepted&){++calls;return nd::Outcome{nd::Status::recovery};}));
    auto wrong_request=*deferred;++wrong_request.ordinal;
    const nd::Outcome final{nd::Status::committed,guide,0,{},"Fixture payment","Fixture delivered"};
    CHECK(!primary.checkpoint_native_dialogue_retained(attached_receipt,*lease,wrong_request)&&
          !primary.complete_checkpoint_native_dialogue(attached_receipt,*lease,wrong_request,final)&&
          !primary.complete_checkpoint_native_dialogue(attached_receipt,*lease,*deferred,nd::Outcome{nd::Status::pending}));
    // Actual same-role terminal delivery, including the negative duplicate
    // and wrong-ordinal checks. The host-only ACK-loss boundary is exercised
    // by the independent ordered speech rebase regression; intentionally
    // expiring the guest's own installed OR would instead retire this link.
    CHECK(primary.complete_checkpoint_native_dialogue(attached_receipt,*lease,*deferred,final)&&
          !primary.complete_checkpoint_native_dialogue(attached_receipt,*lease,*deferred,final)&&
          !primary.checkpoint_native_dialogue_retained(attached_receipt,*lease,*deferred));
    CHECK(attached_wait([&]{dialogue_tick();const auto view=reader.checkpoint_native_dialogue_view(*approval,source_local);return view&&*view==final;}));
    const auto delivered_speech=primary.take_checkpoint_native_dialogue_host_events();
    CHECK(calls==4&&delivered_speech.size()==1&&delivered_speech.front().selected=="Fixture payment");
    CHECK(attached_wait([&]{dialogue_tick();const auto lines=reader.take_checkpoint_native_dialogue_events(*approval,source_local);
        return lines.size()==1&&lines.front().selected=="Fixture payment"&&lines.front().committed;}));
    CHECK(reader.take_checkpoint_native_dialogue_events(*approval,source_local).empty()&&
          primary.take_checkpoint_native_dialogue_host_events().empty()&&calls==4);

    // Actual canonical host journal on the same admitted native socket,
    // independent of the original immutable checkpoint snapshot.
    (void)primary.observe_journal(journal);CHECK(!reader.checkpoint_native_journal_view({}));
    CHECK(attached_wait([&]{dialogue_tick();return reader.request_checkpoint_native_journal(source_local);}));
    CHECK(attached_wait([&]{dialogue_tick();const auto current=reader.checkpoint_native_journal_view(source_local);
        return current&&current->rows==journal.rows;}));
    JournalBook completed=journal;completed.rows.front().phase=QuestPhase::completed;
    completed.rows.push_back({{18,67,0},0,QuestPhase::active,true,"Next original task","Fixture continuation"});
    auto objective=completed.rows.back();for(unsigned i=1;i<=16;++i){objective.objective=std::uint16_t(i);completed.rows.push_back(objective);}
    CHECK(primary.observe_journal(completed));
    CHECK(attached_wait([&]{dialogue_tick();return !reader.checkpoint_native_journal_view(source_local);}));
    CHECK(attached_wait([&]{dialogue_tick();const auto current=reader.checkpoint_native_journal_view(source_local);
        return current&&current->rows==completed.rows&&current->epoch==primary_world;}));
    const auto exact_revision=reader.checkpoint_native_journal_view(source_local)->revision;
    primary.invalidate_journal_observation();
    CHECK(attached_wait([&]{dialogue_tick();return !reader.checkpoint_native_journal_view(source_local);}));
    CHECK(primary.journal()->revision==exact_revision); // withdrawal never fabricates an empty quest journal
    (void)primary.observe_journal(completed);
    CHECK(attached_wait([&]{dialogue_tick();const auto current=reader.checkpoint_native_journal_view(source_local);
        return current&&current->revision==exact_revision&&current->rows==completed.rows;}));
    // Actual attached native vote must not omit even a legacy ordinary
    // Session member. The local pin is independent of every actor/socket.
    namespace rv=remote_native_load_vote;lifetime::Owner load_pin;
    CHECK(!primary.begin_checkpoint_native_load_vote(base,1,load_pin.mark())); // normal member still present
    normal.close();
    CHECK(primary_wait([&]{dialogue_tick();return primary.sync_members().empty()&&primary.begin_checkpoint_native_load_vote(base,1,load_pin.mark());}));
    CHECK(!primary.commit_checkpoint_native_load_vote(1));
    CHECK(attached_wait([&]{dialogue_tick();const auto prompt=reader.checkpoint_native_load_vote_view(source_local);
        return prompt&&prompt->ticket==1&&prompt->required==1&&prompt->phase==rv::Phase::voting;}));
    CHECK(!reader.submit_checkpoint_native_motion(source_local,walk));
    bool wrong_vote_accepted=false;
    CHECK(attached_wait([&]{dialogue_tick();if(!dialogue_aligned())return false;
        if(reader.answer_checkpoint_native_load_vote(source_local,2,true)){wrong_vote_accepted=true;return true;}
        return reader.answer_checkpoint_native_load_vote(source_local,1,true);
    })&&!wrong_vote_accepted&&!reader.answer_checkpoint_native_load_vote(source_local,1,true));
    CHECK(attached_wait([&]{dialogue_tick();const auto state=primary.checkpoint_native_load_vote_state(1);
        const auto guest=reader.checkpoint_native_load_vote_view(source_local);
        return state&&guest&&state->phase==rv::Phase::unanimous&&guest->phase==rv::Phase::unanimous;}));
    CHECK(primary.commit_checkpoint_native_load_vote(1)&&!primary.commit_checkpoint_native_load_vote(1));
    // Fixture consumes consent only, never issues the actual local stock load.
    CHECK(primary.cancel_checkpoint_native_load_vote(1));
    CHECK(attached_wait([&]{dialogue_tick();const auto state=reader.checkpoint_native_load_vote_view(source_local);return state&&state->phase==rv::Phase::cancelled;}));
    for(auto full:cop_campaign_maps::adapters){
        auto map=rv::stock_map(campaign_level_id(full));
        CHECK(map&&cop_campaign_maps::name_of(full)==map);
    }
    auto historical=base;historical.level=campaign_level_id("openxray16:jupiter_underground");
    auto unsupported=historical;unsupported.level=campaign_level_id("openxray16:unknown");
    CHECK(!primary.begin_checkpoint_native_load_vote(unsupported,2,load_pin.mark()));
    CHECK(attached_wait([&]{dialogue_tick();return primary.begin_checkpoint_native_load_vote(historical,2,load_pin.mark());}));
    CHECK(attached_wait([&]{dialogue_tick();const auto state=reader.checkpoint_native_load_vote_view(source_local);return state&&state->ticket==2&&state->target==historical;}));
    CHECK(attached_wait([&]{dialogue_tick();return dialogue_aligned()&&reader.answer_checkpoint_native_load_vote(source_local,2,false);}));
    CHECK(attached_wait([&]{dialogue_tick();const auto state=primary.checkpoint_native_load_vote_state(2);return state&&state->phase==rv::Phase::declined;}));
    CHECK(!primary.commit_checkpoint_native_load_vote(2));
    CHECK(attached_wait([&]{dialogue_tick();return primary.begin_checkpoint_native_load_vote(historical,3,load_pin.mark());}));
    CHECK(attached_wait([&]{dialogue_tick();const auto state=reader.checkpoint_native_load_vote_view(source_local);
        return state&&state->ticket==3&&state->target==historical&&state->local==rv::Choice::pending;}));
    CHECK(attached_wait([&]{dialogue_tick();return dialogue_aligned()&&reader.answer_checkpoint_native_load_vote(source_local,3,true);}));
    CHECK(attached_wait([&]{dialogue_tick();const auto state=primary.checkpoint_native_load_vote_state(3);
        return state&&state->target==historical&&state->phase==rv::Phase::unanimous;}));
    CHECK(primary.commit_checkpoint_native_load_vote(3)&&!primary.commit_checkpoint_native_load_vote(3));
    CHECK(primary.cancel_checkpoint_native_load_vote(3));
    CHECK(attached_wait([&]{dialogue_tick();return primary.begin_checkpoint_native_load_vote(base,4,load_pin.mark());}));
    CHECK(!primary.append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),other_host_credential,true)); // frozen vote roster
    load_pin.retire();const auto cancelled_pin=primary.checkpoint_native_load_vote_state(4);
    CHECK(cancelled_pin&&cancelled_pin->phase==rv::Phase::cancelled&&!primary.commit_checkpoint_native_load_vote(4));
    // Explicit late approval appends one unused stable slot without replacing
    // the same actual existing attachment/source/role/socket.
    std::optional<std::uint8_t> original_slot;
    CHECK(attached_wait([&]{dialogue_tick();original_slot=primary.checkpoint_native_member_slot(*lease,host_credential->binding());
        return original_slot&&*original_slot==2;}));
    CHECK(!primary.append_attached_checkpoint_member(wrong_owner.mark(),attached_source.mark(),other_host_credential,true)&&
          !primary.append_attached_checkpoint_member(attachment_owner.mark(),wrong_owner.mark(),other_host_credential,true)&&
          !primary.append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),other_host_credential,false)&&
          !primary.append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),host_credential,true));
    CHECK(attached_wait([&]{dialogue_tick();return primary.append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),other_host_credential,true);}));
    CHECK(!primary.append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),other_host_credential,true)&&
          primary.checkpoint_native_member_slot(*lease,host_credential->binding())==original_slot&&attached_receipt.live()&&
          primary.ground_generation()==primary_world&&primary.attached_checkpoint_transfer_listener(attachment_owner.mark()));
    Endpoint late_reader;
    CHECK(late_reader.connect_checkpoint_transfer(secondary_port,"127.0.0.1",world,true));
    CHECK(attached_wait([&]{dialogue_tick();late_reader.poll();return late_reader.checkpoint_transfer_selection().has_value();}));
    const auto late_offer=late_reader.checkpoint_transfer_selection();
    CHECK(late_offer&&late_offer->offer.base==base&&late_reader.authorize_checkpoint_transfer(*late_offer,content,other_guest_credential,true));
    CHECK(attached_wait([&]{dialogue_tick();late_reader.poll();return late_reader.received_checkpoint_transfer().has_value();}));
    CHECK(late_reader.received_checkpoint_transfer()->live()&&!late_reader.is_ready()&&attached_receipt.live()&&
          primary.checkpoint_native_member_slot(*lease,host_credential->binding())==original_slot);
    late_reader.close();
    CHECK(attached_wait([&]{dialogue_tick();return primary.attached_checkpoint_transfer_peer_count(attachment_owner.mark())==1;}));
    // A code-free third member enters through the SAME attached source.
    // The existing active peer remains ready at its original slot, while the
    // ungranted pairing cannot vote, read saves, or create a natural actor.
    auto pair_invite=ra::enroll_host(profile,campaign,true);CHECK(pair_invite);
    Cleanup cleanup_pair{profile,campaign,pair_invite->member};
    const auto pair_host=ra::load(ra::Role::host,profile,campaign,pair_invite->member,true);CHECK(pair_host);
    Endpoint pair_reader;
    CHECK(pair_reader.connect_checkpoint_transfer(secondary_port,"127.0.0.1",world,true));
    CHECK(attached_wait([&]{dialogue_tick();pair_reader.poll();return pair_reader.checkpoint_transfer_selection().has_value();}));
    const auto pair_offer=pair_reader.checkpoint_transfer_selection();CHECK(pair_offer);
    CHECK(!pair_reader.begin_checkpoint_ip_pairing(*pair_offer,wrong,true)&&
          !pair_reader.begin_checkpoint_ip_pairing(*pair_offer,content,false)&&
          pair_reader.begin_checkpoint_ip_pairing(*pair_offer,content,true)&&
          !pair_reader.begin_checkpoint_ip_pairing(*pair_offer,content,true));
    CHECK(attached_wait([&]{dialogue_tick();pair_reader.poll();return primary.pending_checkpoint_ip_pairings(attachment_owner.mark()).size()==1;}));
    const auto pending_pair=primary.pending_checkpoint_ip_pairings(attachment_owner.mark()).front();
    CHECK(pending_pair.id&&pending_pair.address=="127.0.0.1"&&pending_pair.code.size()==16&&
          pending_pair.code==pair_reader.checkpoint_ip_pairing_code()&&!pair_reader.checkpoint_ip_pairing_credential()&&
          !pair_reader.received_checkpoint_transfer()&&!pair_reader.is_ready());
    const auto not_pending_id=pending_pair.id==UINT64_MAX?1:pending_pair.id+1;
    CHECK(primary.pending_checkpoint_ip_pairings(wrong_owner.mark()).empty()&&
          !primary.append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),pair_host,true)&&
          !primary.append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),pair_host,true,not_pending_id)&&
          !primary.approve_checkpoint_ip_pairing(attachment_owner.mark(),pending_pair.id,pair_host,true)&&
          !pair_reader.authorize_checkpoint_transfer(*pair_offer,content,other_guest_credential,true));
    CHECK(attached_wait([&]{dialogue_tick();pair_reader.poll();return
        primary.append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),pair_host,true,pending_pair.id);}));
    CHECK(!primary.approve_checkpoint_ip_pairing(attachment_owner.mark(),pending_pair.id,pair_host,false)&&
          !primary.approve_checkpoint_ip_pairing(attachment_owner.mark(),not_pending_id,pair_host,true)&&
          !primary.approve_checkpoint_ip_pairing(attachment_owner.mark(),pending_pair.id,host_credential,true)&&
          primary.approve_checkpoint_ip_pairing(attachment_owner.mark(),pending_pair.id,pair_host,true)&&
          !primary.approve_checkpoint_ip_pairing(attachment_owner.mark(),pending_pair.id,pair_host,true));
    CHECK(attached_wait([&]{dialogue_tick();pair_reader.poll();return bool(pair_reader.checkpoint_ip_pairing_credential());}));
    const auto paired=pair_reader.checkpoint_ip_pairing_credential();CHECK(paired&&!paired->durable()&&
          paired->binding().player()==pair_invite->member&&!pair_reader.received_checkpoint_transfer());
    CHECK(pair_reader.authorize_checkpoint_transfer(*pair_offer,content,paired,true));
    // Simulate an interrupted authorized IP preflight before save transfer
    // completes. The guest still has the opaque credential, not an already
    // staged image or role. A genuinely fresh link must prove that SAME
    // member, with the original immutable checkpoint and content.
    pair_reader.close();CHECK(!pair_reader.checkpoint_transfer_selection());
    CHECK(attached_wait([&]{dialogue_tick();return primary.attached_checkpoint_transfer_peer_count(attachment_owner.mark())==1;}));
    CHECK(pair_reader.connect_checkpoint_transfer(secondary_port,"127.0.0.1",world,true));
    CHECK(attached_wait([&]{dialogue_tick();pair_reader.poll();return pair_reader.checkpoint_transfer_selection().has_value();}));
    const auto recovered_pair_offer=pair_reader.checkpoint_transfer_selection();
    CHECK(recovered_pair_offer&&!(recovered_pair_offer->offer.token==pair_offer->offer.token)&&
          recovered_pair_offer->offer.base==pair_offer->offer.base&&recovered_pair_offer->digest==pair_offer->digest&&
          recovered_pair_offer->content==pair_offer->content&&!pair_reader.checkpoint_ip_pairing_credential()&&
          primary.pending_checkpoint_ip_pairings(attachment_owner.mark()).empty()&&!pair_reader.received_checkpoint_transfer());
    CHECK(!pair_reader.authorize_checkpoint_transfer(*pair_offer,content,paired,true)&&
          pair_reader.authorize_checkpoint_transfer(*recovered_pair_offer,content,paired,true));
    CHECK(attached_wait([&]{dialogue_tick();pair_reader.poll();return pair_reader.received_checkpoint_transfer().has_value();}));
    CHECK(pair_reader.received_checkpoint_transfer()->member().player()==pair_invite->member&&!pair_reader.is_ready()&&
          primary.checkpoint_native_member_slot(*lease,host_credential->binding())==original_slot&&attached_receipt.live());
    // The host's three stable member slots are now allocated. Persist only
    // the real authenticated receipt, then perform a new blank-code menu
    // decision against the actual Windows protected campaign roster.
    CHECK(pair_reader.persist_checkpoint_transfer_member(true));
    pair_reader.close();
    CHECK(attached_wait([&]{dialogue_tick();return primary.attached_checkpoint_transfer_peer_count(attachment_owner.mark())==1;}));
    Endpoint returning_ip;
    CHECK(returning_ip.connect_checkpoint_transfer(secondary_port,"127.0.0.1",world,true));
    CHECK(attached_wait([&]{dialogue_tick();returning_ip.poll();return returning_ip.checkpoint_transfer_selection().has_value();}));
    const auto returning_offer=returning_ip.checkpoint_transfer_selection();CHECK(returning_offer);
    const auto known_profiles=ra::members(ra::Role::guest,returning_offer->offer.target,returning_offer->offer.campaign,true);
    CHECK(known_profiles&&std::find(known_profiles->begin(),known_profiles->end(),pair_invite->member)!=known_profiles->end());
    remote_join_menu::IpGuestProfiles ip_login;
    using IpDecision=remote_join_menu::IpGuestProfiles::Decision;
    const auto decision=ip_login.observe(1,*returning_offer,known_profiles);
    std::optional<personal::Guid> selected_member;
    if(decision==IpDecision::single)selected_member=ip_login.single();
    else{
        // This same-PC ENet fixture may already own the first profile.
        // Real UI must make this exact choice, never silently use front().
        CHECK(decision==IpDecision::multiple);
        remote_join_menu::SavedGuestProfiles picker;
        CHECK(picker.begin(1,*returning_offer,*known_profiles)&&
              picker.choose(1,*returning_offer,pair_invite->member,*known_profiles,true));
        selected_member=picker.selected(1,*returning_offer,*known_profiles);
    }
    CHECK(selected_member&&*selected_member==pair_invite->member);
    const auto returning_key=ra::load(ra::Role::guest,returning_offer->offer.target,returning_offer->offer.campaign,*selected_member,true);
    CHECK(returning_key&&returning_key->durable()&&primary.pending_checkpoint_ip_pairings(attachment_owner.mark()).empty()&&
          !returning_ip.checkpoint_ip_pairing_credential()&&
          returning_ip.authorize_checkpoint_transfer(*returning_offer,content,returning_key,true));
    CHECK(attached_wait([&]{dialogue_tick();returning_ip.poll();return returning_ip.received_checkpoint_transfer().has_value();}));
    CHECK(returning_ip.received_checkpoint_transfer()->member().player()==pair_invite->member&&!returning_ip.is_ready()&&
          primary.checkpoint_native_member_slot(*lease,host_credential->binding())==original_slot&&attached_receipt.live());
    returning_ip.close();
    CHECK(attached_wait([&]{dialogue_tick();return primary.attached_checkpoint_transfer_peer_count(attachment_owner.mark())==1;}));
    CHECK(normal.connect(primary_port,profile)&&primary_wait([&]{dialogue_tick();return normal.is_ready()&&primary.sync_members().size()==1;}));
    const auto normal_after_vote=normal.id();

    attachment_owner.retire();CHECK(!attached_receipt.live()&&!primary.pump_attached_checkpoint_transfer_listener(attachment_owner.mark())&&
          primary.active()&&primary.is_ready()&&normal.is_ready()&&primary.sync_members()==std::vector<std::uint64_t>{normal_after_vote});
    CHECK(primary_wait([&]{return !reader.active()||!refreshed_complete->live();}));
    lifetime::Owner replacement_owner;
    CHECK(primary.attach_checkpoint_transfer_listener(secondary_port,profile,campaign,base,907,"127.0.0.1",
          {host_credential},replacement_owner.mark(),true)&&
          !primary.stop_attached_checkpoint_transfer_listener(attachment_owner.mark()));
    CHECK(primary.publish_attached_checkpoint_transfer(replacement_owner.mark(),profile,campaign,base,content,immutable,attached_source.mark()));
    primary.dialogue_barrier(true); // actual ordinary world's destructive fence
    CHECK(!primary.attached_checkpoint_transfer_listener(replacement_owner.mark())&&primary.active()&&primary.is_ready());
    CHECK(primary.sync_members()==std::vector<std::uint64_t>{normal_after_vote});
    // No physical guests is stronger than no Ready members. An attached
    // listener with only a durable invitation is genuinely empty; even an
    // unfinished authenticated checkpoint socket is not absent. After the
    // exact disconnect, the host may independently choose a local load.
    normal.close();reader.close();primary.close();
    Endpoint no_guest_listener,joining;lifetime::Owner empty_owner,empty_source;
    CHECK(no_guest_listener.listen(primary_port,profile)&&no_guest_listener.ready()&&
          no_guest_listener.checkpoint_native_no_guests()&&
          no_guest_listener.attach_checkpoint_transfer_listener(secondary_port,profile,campaign,base,908,
              "127.0.0.1",{host_credential},empty_owner.mark(),true));
    CHECK(!no_guest_listener.checkpoint_native_no_guests()); // unpublished attachment is not a verified empty source
    CHECK(no_guest_listener.publish_attached_checkpoint_transfer(empty_owner.mark(),profile,campaign,base,content,immutable,empty_source.mark())&&
          no_guest_listener.checkpoint_native_no_guests());
    CHECK(joining.connect_checkpoint_transfer(secondary_port,"127.0.0.1",world,true));
    auto empty_wait=[&](auto condition){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(7);
        while(std::chrono::steady_clock::now()<end){
            no_guest_listener.poll();joining.poll();if(condition())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }return false;};
    CHECK(empty_wait([&]{return joining.checkpoint_transfer_selection().has_value();})&&
          no_guest_listener.sync_members().empty()&&!no_guest_listener.checkpoint_native_no_guests());
    joining.close();
    CHECK(empty_wait([&]{return no_guest_listener.checkpoint_native_no_guests();}));
    std::cout<<"CHECKPOINT_TRANSFER_ENET_OK authenticated distinct exact immutable bytes, live revocation, no Ready\n";
#endif
}
