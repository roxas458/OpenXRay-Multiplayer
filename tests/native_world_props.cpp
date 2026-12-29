#include "oxrmp/world_prop_model_catalog.hpp"
#include <cstdio>
using namespace oxrmp;
namespace wp=native_world_props;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native props line %d: %s\n",__LINE__,#x);return 1;}}while(false)
int main(){
    const native_guest_actor::View own{{17,3,{{100,200,-300},9000,750},3000,6,{44,71,2,7},{5,17},5},11,19};
    const wp::Scope scope{own.offer,own.grant,own.world,own.sequence,native_guest_actor::game_identity(own)};
    corpse_pose::Snapshot a;a.id=1;a.model=2;a.rig=3;a.visible=1;a.bones=1;a.root_rotation={0,0,0,32767};a.pose.push_back({{0,0,0},{0,0,0,32767}});
    auto b=a;b.id=2;b.root_cm={10000,0,0};
    wp::Rows rows{{wp::Kind::physical,a},{wp::Kind::container,b}};CHECK(wp::valid(rows));
    CHECK(wp::contains_exact_source(rows,{rows[0]})&&wp::recipient_rows(rows,{0,0,0})==rows);
    // Keep exactly the nearest 12, breaking equal distances by stable ID.
    wp::Rows nearest_candidates;
    for(std::uint64_t id=1;id<=24;++id){auto v=a;v.id=id;v.root_cm={id<=4?100:10,0,0};nearest_candidates.push_back({wp::Kind::physical,v});}
    const auto nearest_rows=wp::recipient_rows(nearest_candidates,{0,0,0});CHECK(nearest_rows.size()==wp::max_rows);
    for(std::size_t i=0;i<nearest_rows.size();++i)CHECK(nearest_rows[i].pose.id==i+5);

    wp::Page p{wp::Op::page,scope,1,100,2,0,rows[0]};auto bytes=wp::wire::encode(p);CHECK(!bytes.empty()&&bytes.size()<1200);
    auto decoded=wp::wire::decode(bytes.data(),bytes.size());CHECK(decoded&&decoded->row==p.row);
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!wp::wire::decode(bytes.data(),n));
    using namespace std::chrono;const auto t=wp::Clock::time_point{}+seconds(10);
    wp::Mirror mirror;CHECK(mirror.apply(own,p,t)&&!mirror.fresh(t));
    auto second=p;second.index=1;second.row=rows[1];CHECK(mirror.apply(own,second,t+milliseconds(100)));
    CHECK(mirror.fresh(t+milliseconds(1699))->rows==rows&&!mirror.fresh(t+milliseconds(1700)));
    auto invalid=second;invalid.sequence=2;CHECK(!mirror.apply(own,invalid,t+seconds(2)));
    wp::Page missing{wp::Op::incomplete,scope,2};CHECK(mirror.apply(own,missing,t+seconds(2))&&!mirror.fresh(t+seconds(2)));
    // Only an accepted complete/unavailable projection proves subscription.
    // A delayed or abandoned first prefix cannot stop the bounded repair.
    wp::Mirror initial;
    CHECK(initial.apply(own,p,t)&&!initial.seen()&&!initial.fresh(t));
    CHECK(initial.apply(own,second,t+seconds(2))&&!initial.seen()&&!initial.fresh(t+seconds(2)));
    auto new_first=p;new_first.sequence=2;auto new_last=second;new_last.sequence=2;
    CHECK(initial.apply(own,new_first,t+seconds(3))&&!initial.seen());
    CHECK(initial.apply(own,new_last,t+seconds(3)+milliseconds(100))&&initial.seen());
    CHECK(!initial.fresh(t+seconds(6))&&initial.seen()); // expiry doesn't restart negotiation
    wp::Mirror absent;CHECK(absent.apply(own,missing,t)&&absent.seen()&&!absent.fresh(t));
    wp::Mirror empty;wp::Page empty_page{wp::Op::page,scope,1,0,0,0,{}};
    CHECK(empty.apply(own,empty_page,t)&&empty.seen()&&empty.fresh(t)->rows.empty());
    auto moved=rows;++moved[0].pose.root_cm[0];CHECK(!wp::contains_exact_source(moved,{rows[0]})&&wp::contains_source_identity(moved,{rows[0]}));
    moved[0].pose.model++;CHECK(!wp::contains_source_identity(moved,{rows[0]}));
    moved=rows;moved.erase(moved.begin());CHECK(!wp::contains_source_identity(moved,{rows[0]}));
    // A very delayed legitimate final page must discard, not disconnect
    // the same live owner, resurrect a prop, or freshen the previous image.
    p.sequence=3;second.sequence=3;CHECK(mirror.apply(own,p,t+seconds(3)));
    CHECK(mirror.apply(own,second,t+seconds(5))&&!mirror.fresh(t+seconds(5)));
    CHECK(mirror.apply(own,second,t+seconds(5))&&!mirror.fresh(t+seconds(5)));
    p.sequence=4;second.sequence=4;
    CHECK(mirror.apply(own,p,t+seconds(6)));
    auto changed_age=second;++changed_age.source_age_ms;CHECK(!mirror.apply(own,changed_age,t+seconds(6)));
    CHECK(mirror.apply(own,second,t+seconds(6)+milliseconds(10))&&mirror.fresh(t+seconds(6))->rows==rows);
    auto rewind=p;rewind.sequence=5;CHECK(!mirror.apply(own,rewind,t+seconds(5)));
    wp::Page rewind_incomplete{wp::Op::incomplete,scope,5};CHECK(!mirror.apply(own,rewind_incomplete,t+seconds(5)));
    // Actual source visibility and near rank are distinct. A current
    // visible ID can rank out of the expensive palette union without
    // clearing a previously visible image. Real hide/pickup omits the ID.
    const wp::Rows rank_shift{rows[1]};
    CHECK(wp::valid_visible_ids({1,2},rank_shift)&&!wp::withdrew_visible_source(rank_shift,{1,2},rows));
    CHECK(wp::valid_visible_ids({2},rank_shift)&&wp::withdrew_visible_source(rank_shift,{2},rows));
    CHECK(!wp::valid_visible_ids({1,1,2},rank_shift)&&!wp::valid_visible_ids({1},rank_shift));
    auto replaced=rows;replaced[0].pose.rig++;
    CHECK(wp::withdrew_visible_source(replaced,{1,2},rows));
    auto moved_palette=rows;moved_palette[0].pose.root_cm[0]++;
    CHECK(!wp::withdrew_visible_source(moved_palette,{1,2},rows));
    // While an actual replacement is assembled over several delayed pages,
    // the explicit incomplete generation discards the old committed image.
    // A previous last fragment cannot restore the hidden prop.
    const auto fresh_time=t+seconds(6)+milliseconds(100);
    CHECK(mirror.fresh(fresh_time));
    wp::Page withdrawal{wp::Op::incomplete,scope,5};
    CHECK(mirror.apply(own,withdrawal,fresh_time)&&!mirror.fresh(fresh_time));
    CHECK(!mirror.apply(own,second,fresh_time+milliseconds(10))&&!mirror.fresh(fresh_time+milliseconds(10)));
    p.sequence=6;second.sequence=6;
    CHECK(mirror.apply(own,p,fresh_time+milliseconds(20))&&!mirror.fresh(fresh_time+milliseconds(400)));
    CHECK(mirror.apply(own,second,fresh_time+milliseconds(400))&&mirror.fresh(fresh_time+milliseconds(400))->rows==rows);
    wp::Track track;auto moved_row=rows[0];moved_row.pose.root_cm[0]=100;moved_row.pose.pose[0].mm[1]=100;
    CHECK(track.accept(rows[0],t)&&track.accept(moved_row,t+milliseconds(100)));
    const auto midpoint=track.sample(t+milliseconds(150));CHECK(midpoint&&midpoint->pose.root_cm[0]==50&&midpoint->pose.pose[0].mm[1]==50);
    CHECK(track.accept(moved_row,t+milliseconds(160))&&track.sample(t+milliseconds(200))==std::optional<wp::Row>(moved_row));
    // Distinct moving samples arriving at 250ms cadence should blend over
    // their observed interval, not freeze after a fixed 100ms interpolation.
    wp::Track delayed;auto p1=rows[0];auto p2=p1;p2.pose.root_cm[0]=100;
    auto p3=p2;p3.pose.root_cm[0]=200;
    CHECK(delayed.accept(p1,t)&&delayed.accept(p2,t+milliseconds(250)));
    CHECK(delayed.sample(t+milliseconds(375))->pose.root_cm[0]==50);
    CHECK(delayed.accept(p2,t+milliseconds(400))); // unchanged heartbeat
    CHECK(delayed.accept(p3,t+milliseconds(500)));
    CHECK(delayed.sample(t+milliseconds(625))->pose.root_cm[0]==150);
    CHECK(delayed.sample(t+milliseconds(750))==std::optional<wp::Row>(p3));
    // Long idle gaps are not an estimate of current motion. Correction
    // stays immediate rather than gliding through an old physical state.
    auto p4=p3;p4.pose.root_cm[0]=250;
    CHECK(delayed.accept(p4,t+seconds(3))&&delayed.sample(t+seconds(3))==std::optional<wp::Row>(p4));
    auto teleported=moved_row;teleported.pose.root_cm[0]=9000;CHECK(track.accept(teleported,t+milliseconds(300))&&track.sample(t+milliseconds(301))==std::optional<wp::Row>(teleported));
    CHECK(wp::model("physics\\door\\sample.ogf")=="physics\\door\\sample"&&wp::model("actors\\stalker").empty());
    CHECK(wp::model("dynamics\\artefacts\\af_sample.ogf")=="dynamics\\artefacts\\af_sample");
    CHECK(wp::model("artefacts\\af_sample.ogf")=="artefacts\\af_sample"&&wp::model("artefacts\\..\\actors\\x.ogf").empty());
    // Actual local prop folders are optional. A failed whole parent
    // census or any known-present root must not publish an earlier prefix.
    wp::LocalModelCatalog catalog;
    const auto door_id=model_id("physics\\door\\sample"),art_id=model_id("artefacts\\sample");
    unsigned root_scans=0,file_scans=0;bool parent_ok=false,dynamics_ok=false,artefacts=false,unexpected_root=false;
    const auto scan_roots=[&](const auto& offer){
        ++root_scans;
        if(!offer("PHYSICS/")||!offer("dynamics\\")||!offer("actors\\"))return false;
        if(artefacts&&!offer("artefacts\\"))return false;
        return parent_ok;
    };
    const auto scan_files=[&](const char* root,std::size_t remaining,const auto& offer){
        ++file_scans;const std::string_view name(root);
        if(!remaining)return false;
        if(name=="physics\\")return offer("door\\sample.OGF")&&offer("../unsafe.ogf")&&offer("not_a_model.dds");
        if(name=="dynamics\\")return dynamics_ok; // genuine empty present root
        if(name=="artefacts\\"&&artefacts)return offer("sample.ogf");
        unexpected_root=true;return false;
    };
    CHECK(catalog.get(door_id,t,scan_roots,scan_files).empty()&&!catalog.built()&&root_scans==1&&!file_scans);
    parent_ok=true;
    CHECK(catalog.get(door_id,t+seconds(1),scan_roots,scan_files).empty()&&root_scans==1);
    CHECK(catalog.get(door_id,t+seconds(2),scan_roots,scan_files).empty()&&!catalog.built()&&file_scans==2);
    dynamics_ok=true;
    CHECK(catalog.get(door_id,t+seconds(3),scan_roots,scan_files).empty()&&file_scans==2);
    CHECK(catalog.get(door_id,t+seconds(4),scan_roots,scan_files)=="physics\\door\\sample"&&catalog.built()&&!unexpected_root);
    CHECK(catalog.get(door_id,t+seconds(5),scan_roots,scan_files)=="physics\\door\\sample"&&root_scans==3);
    artefacts=true;
    CHECK(catalog.get(art_id,t+seconds(13),scan_roots,scan_files).empty()&&root_scans==3);
    CHECK(catalog.get(art_id,t+seconds(14),scan_roots,scan_files)=="artefacts\\sample"&&root_scans==4&&!unexpected_root);
    // Exact local existence can disappear even after a successful listing;
    // invalidate the catalogue and back off rather than trust the cached path.
    catalog.withdraw(t+seconds(15));
    CHECK(!catalog.built()&&catalog.get(door_id,t+seconds(16),scan_roots,scan_files).empty()&&root_scans==4);
    CHECK(catalog.get(door_id,t+seconds(17),scan_roots,scan_files)=="physics\\door\\sample"&&root_scans==5);
    // Same total file budget across all roots, including non-model entries.
    // The portable policy independently refuses overflow even if the native
    // callback ignored its abort signal; prefix must remain unavailable.
    wp::LocalModelCatalog bounded;
    bool overflow=true;
    const auto two_roots=[](const auto& offer){return offer("physics\\")&&offer("dynamics\\");};
    const auto scan_many_files=[&](const char* root,std::size_t remaining,const auto& offer){
        if(std::string_view(root)=="physics\\"){
            if(remaining!=wp::LocalModelCatalog::max_files||!offer("door\\sample.ogf"))return false;
            for(std::size_t n=1;n<wp::LocalModelCatalog::max_files;++n)if(!offer("unused.dds"))return false;
            return true;
        }
        if(remaining)return false;
        if(overflow)(void)offer("x.ogf"); // ignore false intentionally
        return true;
    };
    CHECK(bounded.get(door_id,t,two_roots,scan_many_files).empty()&&!bounded.built());
    overflow=false;
    CHECK(bounded.get(door_id,t+seconds(2),two_roots,scan_many_files)=="physics\\door\\sample"&&bounded.built());
    wp::LocalModelCatalog folders_bound;
    const auto bad_folders=[](const auto& offer){
        for(std::size_t i=0;i<=wp::LocalModelCatalog::max_folders;++i)(void)offer("physics\\");
        return true;
    };
    CHECK(folders_bound.get(door_id,t,bad_folders,scan_many_files).empty()&&!folders_bound.built());

    // An actual unseen hidden artefact consumes no public ID. Previously
    // observed native birth remains private on hide, reveals the same ID;
    // an unrelated replacement may not inherit a stale visible artifact.
    using Admission=wp::SlotAdmission;
    CHECK(wp::source_admission(true,false,false)==Admission::withhold);
    CHECK(wp::source_admission(true,false,true)==Admission::retain);
    CHECK(wp::source_admission(true,true,true)==Admission::retain);
    CHECK(wp::source_admission(true,true,false)==Admission::issue);
    CHECK(wp::source_admission(false,false,false)==Admission::issue); // ordinary canonical prop policy unchanged

    return 0;
}
