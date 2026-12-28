#include "oxrmp/checkpoint_transfer.hpp"
#include <iostream>
using namespace oxrmp;
namespace ct=checkpoint_transfer;
#define CHECK(x) do{if(!(x)){std::cerr<<"checkpoint transfer line "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
    const auto abc=checkpoint_digest::sha256("abc",3);
    const ct::Digest expected{{0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,
        0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad}};
    CHECK(abc==expected);
    checkpoint_digest::Sha256 streamed;CHECK(streamed.update("a",1)&&streamed.update("bc",2)&&streamed.finish()==expected&&!streamed.update("x",1));
    const auto empty=checkpoint_digest::sha256(nullptr,0);
    const ct::Digest empty_expected{{0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,
        0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55}};
    CHECK(empty==empty_expected);
    const Bytes long_vector(1000,'a');const ct::Digest long_expected{{0x41,0xed,0xec,0xe4,0x2d,0x63,0xe8,0xd9,0xbf,0x51,0x5a,0x9b,0xa6,0x93,0x2e,0x1c,0x20,0xcb,0xc9,0xf5,0xa5,0xd1,0x34,0x64,0x5a,0xdb,0x5d,0xb1,0xb9,0x73,0x7e,0xa3}};
    checkpoint_digest::Sha256 segments;CHECK(segments.update(long_vector.data(),63)&&segments.update(long_vector.data()+63,129)&&
        segments.update(long_vector.data()+192,808)&&segments.finish()==long_expected&&
        checkpoint_digest::sha256(long_vector.data(),long_vector.size())==long_expected);
    const party_profile::World world{{1,2},{3,4}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"transfer"),wire_version};
    Bytes image(9000,0x5a);image[0]=image[1]=image[2]=image[3]=0xff;
    image[4]=1;image[5]=image[6]=image[7]=0;image[8]=42;image[9]=image[10]=image[11]=0;
    const auto receipt=ct::fingerprint(image.data(),image.size());
    bootstrap::Offer offer{{1,2,3,4},profile,{2,campaign_level_id(profile.adapter),receipt,image.size(),1},0,0,receipt,{8,9},bootstrap::Basis::checkpoint_bound};
    ct::Selection selection{offer,checkpoint_digest::sha256(image.data(),image.size()),abc};
    CHECK(ct::valid(selection)&&ct::world_matches(world,profile)&&ct::verify_image(offer,image,selection.digest));
    auto changed=image;changed.back()^=1;CHECK(!ct::verify_image(offer,changed,selection.digest));
    auto wrong=selection;wrong.content[0]^=1;CHECK(!ct::same(selection,wrong)&&ct::auth_content(selection)!=ct::auth_content(wrong));
    wrong=selection;wrong.offer.basis=bootstrap::Basis::live_after_save;CHECK(!ct::valid(wrong));
    const auto hello=ct::wire::hello(ct::ClientHello{world});CHECK(hello.size()==40&&ct::wire::hello(hello.data(),hello.size())->world==world);
    auto packed=ct::wire::selection(selection);
    CHECK(!packed.empty()&&ct::same(selection,*ct::wire::selection(packed.data(),packed.size()))&&!ct::wire::selection(packed.data(),packed.size()-1));
    ct::Data row{ct::Op::chunk,offer.token,2,0,Bytes(image.begin(),image.begin()+ct::chunk_bytes)};
    CHECK(ct::wire::encode(row).empty());row.tag.fill(0x35);
    const auto frame=ct::wire::encode(row);CHECK(!frame.empty()&&ct::wire::decode(frame.data(),frame.size())->bytes==row.bytes);
    // Existing OT1 header fixture: token {1,2,3,4}, serial 2, offset 258,
    // a two-byte tail, then the received 32-byte tag. No new wire version.
    const std::uint8_t tail[]{0x12,0x34};
    Bytes expected_tail(54,0);
    expected_tail[0]='O';expected_tail[1]='T';expected_tail[2]=1;expected_tail[3]=4;
    expected_tail[4]=1;expected_tail[12]=2;expected_tail[20]=3;expected_tail[28]=4;
    expected_tail[36]=2;expected_tail[44]=2;expected_tail[45]=1;expected_tail[52]=2;
    expected_tail.insert(expected_tail.end(),{0x12,0x34});
    auto exact=ct::wire::chunk_payload(offer.token,2,258,tail,sizeof tail);
    CHECK(exact==expected_tail&&!ct::wire::append_tag(exact,{})&&exact==expected_tail);
    expected_tail.insert(expected_tail.end(),32,0x35);
    CHECK(ct::wire::append_tag(exact,row.tag)&&exact==expected_tail);
    const auto decoded_tail=ct::wire::decode(exact.data(),exact.size());
    CHECK(decoded_tail&&decoded_tail->offset==258&&decoded_tail->bytes.size()==2&&decoded_tail->tag==row.tag);
    const auto view=ct::wire::chunk_view(exact.data(),exact.size());
    CHECK(view&&view->bytes==exact.data()+ct::wire::signed_header&&view->size==sizeof tail&&
          view->token==offer.token&&view->serial==2&&view->offset==258&&view->tag==row.tag);
    // The production verifier reads the same fixed header and payload bytes
    // as the original signed encoder, without retaining ENet's packet.
    const auto owned_body=ct::wire::payload(*decoded_tail);
    CHECK(owned_body.size()+view->tag.size()==exact.size()&&std::equal(owned_body.begin(),owned_body.end(),exact.begin()));
    CHECK(!ct::wire::chunk_view(nullptr,0)&&!ct::wire::chunk_view(exact.data(),exact.size()-1));
    auto trailing=exact;trailing.push_back(0);CHECK(!ct::wire::chunk_view(trailing.data(),trailing.size()));
    auto other=exact;other[3]=std::uint8_t(ct::Op::begin);CHECK(!ct::wire::chunk_view(other.data(),other.size()));
    auto no_tag=exact;std::fill(no_tag.end()-32,no_tag.end(),0);CHECK(!ct::wire::chunk_view(no_tag.data(),no_tag.size()));
    auto no_serial=exact;std::fill(no_serial.begin()+36,no_serial.begin()+44,0);
    CHECK(!ct::wire::chunk_view(no_serial.data(),no_serial.size()));
    auto maximum=ct::wire::chunk_payload(offer.token,2,0,image.data(),ct::chunk_bytes);
    CHECK(ct::wire::append_tag(maximum,row.tag)&&maximum==frame);
    constexpr auto image_limit=checkpoint_size::compressed_max+checkpoint_size::header_bytes;
    const auto full_view=ct::wire::chunk_view(maximum.data(),maximum.size());
    CHECK(full_view&&full_view->size==ct::chunk_bytes&&full_view->bytes==maximum.data()+ct::wire::signed_header);
    auto past_end=exact;std::fill(past_end.begin()+44,past_end.begin()+52,0xff);
    CHECK(!ct::wire::chunk_view(past_end.data(),past_end.size())&&!ct::wire::decode(past_end.data(),past_end.size()));
    CHECK(ct::wire::chunk_payload(offer.token,2,image_limit-1,tail,1).size()==ct::wire::signed_header+1);
    CHECK(ct::wire::chunk_payload(offer.token,2,image_limit-1,tail,2).empty());
    CHECK(ct::wire::chunk_payload(offer.token,2,UINT64_MAX,tail,1).empty());
    CHECK(ct::wire::chunk_payload({},2,0,tail,1).empty()&&ct::wire::chunk_payload(offer.token,0,0,tail,1).empty());
    CHECK(ct::wire::chunk_payload(offer.token,2,0,nullptr,1).empty()&&ct::wire::chunk_payload(offer.token,2,0,tail,0).empty());
    CHECK(ct::wire::chunk_payload(offer.token,2,0,image.data(),ct::chunk_bytes+1).empty());
    CHECK(!ct::wire::decode(frame.data(),frame.size()-1));row.bytes.push_back(1);CHECK(ct::wire::encode(row).empty());
    row={ct::Op::end,offer.token,4,offer.base.byte_count,{1}};row.tag.fill(1);CHECK(ct::wire::encode(row).empty());
    row={ct::Op::chunk,offer.token,1,UINT64_MAX,{1}};row.tag.fill(1);CHECK(ct::wire::encode(row).empty());
    for(auto op:{ct::Op::native_request,ct::Op::native_approved,ct::Op::native_ack,ct::Op::native_confirmed,ct::Op::native_keepalive}){
        ct::Data native{op,offer.token,7,offer.base.byte_count};native.tag.fill(0x54);
        const auto bytes=ct::wire::encode(native);
        const auto decoded=ct::wire::decode(bytes.data(),bytes.size());
        CHECK(decoded&&decoded->op==op&&decoded->serial==7&&decoded->offset==offer.base.byte_count&&decoded->bytes.empty());
        native.bytes.push_back(1);CHECK(ct::wire::encode(native).empty());
    }
    for(auto op:{ct::Op::load_reserve,ct::Op::load_granted,ct::Op::load_started}){
        ct::Data load{op,offer.token,7,offer.base.byte_count};load.tag.fill(0x54);
        const auto bytes=ct::wire::encode(load);CHECK(ct::wire::decode(bytes.data(),bytes.size()));
        load.bytes.push_back(1);CHECK(ct::wire::encode(load).empty());
    }
    const ct::LoadChallenge load{17,abc};const auto challenge=ct::challenge_bytes(load);
    CHECK(challenge.size()==40&&ct::load_challenge(challenge)&&ct::load_challenge(challenge)->reservation==17&&
          ct::load_challenge(challenge)->nonce==abc&&ct::challenge_bytes({0,abc}).empty()&&ct::challenge_bytes({17,{}}).empty());
    for(auto op:{ct::Op::load_resume,ct::Op::load_rechecked,ct::Op::load_recheck_ack}){
        ct::Data packet{op,offer.token,9,offer.base.byte_count,challenge};packet.tag.fill(0x54);
        const auto bytes=ct::wire::encode(packet);const auto decoded=ct::wire::decode(bytes.data(),bytes.size());
        CHECK(decoded&&decoded->bytes==challenge);
        packet.bytes.pop_back();CHECK(ct::wire::encode(packet).empty());
        packet.bytes=Bytes(40,0);CHECK(ct::wire::encode(packet).empty());
    }
    const ct::PendingFeedback pending{{56,2,7,9},3,1,{{-10,20,30},9000,1000},-500};
    const auto pending_bytes=ct::pending_feedback_bytes(pending);
    CHECK(pending_bytes.size()==62&&ct::pending_feedback(pending_bytes)&&ct::same(*ct::pending_feedback(pending_bytes),pending));
    for(auto op:{ct::Op::native_pending_feedback,ct::Op::native_pending_feedback_ack}){
        ct::Data packet{op,offer.token,10,offer.base.byte_count,pending_bytes};packet.tag.fill(0x54);
        const auto bytes=ct::wire::encode(packet);const auto decoded=ct::wire::decode(bytes.data(),bytes.size());
        CHECK(decoded&&decoded->bytes==pending_bytes);
        packet.bytes.pop_back();CHECK(ct::wire::encode(packet).empty());
    }
    auto bad_pending=pending;bad_pending.body.health=0;CHECK(ct::pending_feedback_bytes(bad_pending).empty());
    bad_pending=pending;bad_pending.pitch=8901;CHECK(ct::pending_feedback_bytes(bad_pending).empty());
    std::cout<<"CHECKPOINT_TRANSFER_CODEC_OK exact typed bounded image integrity, no path or native action\n";
}
