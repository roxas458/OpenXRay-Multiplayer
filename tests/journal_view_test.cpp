#include "../adapters/openxray16/journal_view.hpp"
#include "../adapters/openxray16/observer_journal_view.hpp"
#include "../adapters/openxray16/managed_party_radar.hpp"
#include <iostream>
#include <algorithm>
#include <memory>
#include <stdexcept>
using namespace oxrmp;
using namespace oxrmp::journal_view;
namespace jv=oxrmp::journal_view;
#define CHECK(v) do { if(!(v)) throw std::runtime_error(#v); } while(false)

static JournalBook book() {
    JournalBook b; b.revision=1; b.omitted=4;
    for(unsigned i=0;i<80;i++){
        JournalRow r{}; r.key.task=i/4+1; r.key.received=100; r.key.occurrence=0;
        r.objective=i%4; r.phase=QuestPhase::active; r.selected=i==9;
        r.title="Row "+std::to_string(i); r.description=std::string(165,'a')+" END 100%";
        b.rows.push_back(r);
    }
    return b;
}
static float glyphs(std::string_view s) {
    std::size_t n=0; for(unsigned char c:s) if((c&0xc0)!=0x80) ++n;
    return float(n)*7.f;
}
int main() {
    Model m; auto render=[&](bool ru=false){return page(m,ru,435,16,glyphs);};
    auto has=[&](const auto& pg,std::string_view s){
        for(const auto& l:pg.lines) if(l.text.find(s)!=std::string::npos) return true;
        return false;
    };
    CHECK(!m.press(jv::Action::next,4)); CHECK(!m.open());
    CHECK(m.press(jv::Action::toggle,4)); CHECK(has(render(),"Waiting")); CHECK(!has(render(),"No tasks"));
    JournalBook empty; empty.revision=1; CHECK(m.update(empty)); CHECK(has(render(),"No tasks"));
    auto b=book(); b.revision=2; CHECK(m.update(b)); CHECK(m.index()==9); CHECK(!m.update(b));
    auto p=render(); CHECK(has(p,"Read-only")); CHECK(has(p,"4")); CHECK(has(p,"Objective 1")); CHECK(has(p,"active"));
    CHECK(m.press(jv::Action::last,4)); CHECK(m.index()==79); CHECK(has(render(),"Row 79"));
    CHECK(m.press(jv::Action::page_up,7)); CHECK(m.index()==72);
    CHECK(m.press(jv::Action::first,4)); CHECK(m.index()==0);
    for(std::size_t i=0;i<80;i++){
        CHECK(m.index()==i); CHECK(has(render(),"Row "+std::to_string(i)));
        m.press(jv::Action::next,5);
    }
    auto key=b.rows[79].key; b.rows.erase(b.rows.begin(),b.rows.begin()+4); ++b.revision;
    CHECK(m.update(b)); CHECK(m.index()==75); CHECK(m.item()&&m.item()->key==key);
    m.press(jv::Action::details,5); CHECK(m.detailed()); CHECK(has(render(),"END 100%"));
    b.rows.back().description="%c[0,255,255,255]a\t100%\xe2\x80\xae ok";
    ++b.revision; CHECK(m.update(b)); CHECK(has(render(),"a 100% ok"));
    CHECK(m.press(jv::Action::back,5)); CHECK(!m.detailed()&&m.open());
    auto ru=render(true);
    CHECK(!has(ru,"Read-only")); for(auto& l:ru.lines) CHECK(dialogue_view::valid_utf8(l.text));
    for(auto count: {6u,11u,35u}) for(float width:{120.f,435.f,1000.f}){
        auto rp=page(m,true,width,count,glyphs); CHECK(rp.lines.size()<=count);
        for(auto& l:rp.lines) {CHECK(glyphs(l.text)<=width);CHECK(dialogue_view::valid_utf8(l.text));}
    }
    CHECK(font_bytes(" ",false,true)==" ");
    CHECK(font_bytes("100%",false,false)=="100%");
    CHECK(font_bytes("\xd0\x96",false,true)==std::string("\xc6",1));
    CHECK(font_bytes("\xd0\x96",true,true)=="\xd0\x96");
    CHECK(m.press(jv::Action::back,5)); CHECK(!m.open());
    CHECK(!m.press(jv::Action::back,5)); m.clear(); CHECK(m.index()==0&&!m.open());
    m.press(jv::Action::toggle,5); CHECK(has(render(),"Waiting"));
    JournalBook full;full.revision=1;full.rows.reserve(journal_rows_max);
    for(std::size_t i=0;i<journal_rows_max;++i){
        JournalRow r{};r.key.task=1;r.objective=static_cast<std::uint16_t>(i);
        r.title="Task";r.description=std::string(378,'x')+"FINISH";full.rows.push_back(std::move(r));
    }
    CHECK(m.update(full));auto rp=page(m,false,224,10,glyphs);
    for(std::size_t i=0;i<journal_rows_max;i+=rp.nav_step){
        CHECK(m.index()==i);
        m.press(jv::Action::page_down,rp.nav_step);
    }
    CHECK(m.index()==journal_rows_max-1);m.press(jv::Action::details,5);
    rp=page(m,false,168,8,glyphs);CHECK(rp.detail_last>4&&!has(rp,"FINISH"));
    m.press(jv::Action::last,rp.nav_step,rp.detail_last);
    CHECK(has(page(m,false,168,8,glyphs),"FINISH"));
    m.press(jv::Action::first,rp.nav_step,rp.detail_last);CHECK(m.line()==0);
    full.rows.clear();++full.revision;CHECK(m.update(full));CHECK(!m.item()&&!m.detailed());
    JournalBook before;before.epoch=1;before.revision=1;before.rows.push_back({{4,5,0},0,QuestPhase::failed,false,"Too late",""});
    auto after=before;after.epoch=3;after.rows[0].phase=QuestPhase::active;
    CHECK(m.update(before)&&m.update(after)&&m.item()->phase==QuestPhase::active);
    // Managed guest/late join: original root-only objective text, every
    // recorded completed/failed row, and exact stage cursor are accessible.
    namespace oj=oxrmp::observer_journal_display;
    namespace radar=oxrmp::managed_party_radar;
    // The local selected PDA row cannot redirect the genuine tracked mark.
    auto host_book=std::make_shared<JournalBook>();host_book->epoch=7;host_book->revision=3;
    host_book->rows.push_back({{4,5,0},0,QuestPhase::active,true,"Task",""});
    host_book->rows.push_back({{4,5,0},1,QuestPhase::active,true,"Objective",""});
    native_quest_markers::Frame mark_frame{};mark_frame.available=true;mark_frame.level=42;
    mark_frame.revision=3;mark_frame.ack.scope.world=7;
    mark_frame.source.rows={{{4,5,0},0,1800,1200},{{4,5,0},1,2200,2700}};
    auto marks=std::make_shared<const native_quest_markers::Frame>(mark_frame);
    auto target=oj::tracked_marker(host_book,marks,42);CHECK(target&&target->objective==1&&target->x_cm==2200);
    CHECK(!oj::tracked_marker(host_book,marks,43));
    auto ambiguous=std::make_shared<JournalBook>(*host_book);ambiguous->rows.push_back({{7,8,0},0,QuestPhase::active,true,"Other",""});
    CHECK(!oj::tracked_marker(ambiguous,marks,42));
    auto current=std::make_shared<JournalBook>(*host_book);++current->revision;CHECK(!oj::tracked_marker(current,marks,42));

    struct RadarPeer {std::uint64_t visual;};
    const std::array<RadarPeer,2> for_first{{{32},{55}}}, for_second{{{21},{55}}}, for_third{{{21},{32}}};
    CHECK(radar::companion_rank(21,for_first,32)==2&&radar::companion_rank(21,for_first,55)==3);
    CHECK(radar::companion_rank(32,for_second,21)==1&&radar::companion_rank(32,for_second,55)==3);
    CHECK(radar::companion_rank(55,for_third,21)==1&&radar::companion_rank(55,for_third,32)==2);
    const auto ahead=radar::project({0,0,0},0,{0,20,2000});
    CHECK(ahead.metres==20.&&!ahead.beyond&&std::abs(ahead.x)<.001f&&std::abs(ahead.y+.5f)<.001f);
    const auto right=radar::project({0,0,0},0,{4000,0,0});
    CHECK(right.metres==40.&&!right.beyond&&std::abs(right.x-1.f)<.001f&&std::abs(right.y)<.001f);
    const auto turn=radar::project({0,0,0},9000,{10000,0,0});
    CHECK(turn.metres==100.&&turn.beyond&&std::abs(turn.x)<.001f&&std::abs(turn.y+1.f)<.001f);
    const auto opposite=radar::project({100,0,100},18000,{100,0,1100});
    CHECK(!opposite.beyond&&std::abs(opposite.y-.25f)<.001f);
    const auto edge=radar::project({-100000000,0,-100000000},0,{100000000,0,100000000});
    CHECK(edge.beyond&&std::abs(edge.x*edge.x+edge.y*edge.y-1.f)<.001f);

    const auto deck=radar::project({0,-200,0},0,{0,400,0});
    const auto under=radar::project({0,400,0},0,{0,-200,0});
    CHECK(deck.x==0.f&&deck.y==0.f&&deck.metres==0.&&deck.distance_m==6.&&!deck.beyond);
    CHECK(std::string(radar::elevation_hint(deck))=="^"&&std::string(radar::elevation_hint(under))=="v");
    const auto slope=radar::project({0,0,0},0,{300,400,0});
    CHECK(slope.metres==3.&&slope.distance_m==5.);
    for(const int dy:{-250,-249,249,250}) {
        const auto p=radar::project({0,0,0},0,{0,dy,0});
        CHECK(std::string(radar::elevation_hint(p))==(dy<=-250?"v":dy>=250?"^":""));
    }
    const auto steep=radar::project({0,0,0},0,{0,5000,0});
    CHECK(steep.distance_m==50.&&!steep.beyond);
    const auto extreme=radar::project({0,INT32_MIN,0},0,{0,INT32_MAX,0});
    CHECK(extreme.distance_m>42949672.&&extreme.distance_m<42949673.);
    auto radar_glyphs=[](std::string_view t){return float(t.size());};
    auto shorten=[&](std::string_view t,float px){return journal_view::fit(t,px,radar_glyphs);};
    CHECK(radar::legend("P3^","long-callsign","12 m",14.f,radar_glyphs,shorten)=="P3^ lo... 12 m");
    CHECK(radar::legend("P3^","long-callsign","12 m",10.f,radar_glyphs,shorten)=="P3^ 12 m");
    CHECK(radar::legend("P2","","2 m",9.f,radar_glyphs,shorten)=="P2 2 m");

    CHECK(oj::map_guidance(0,0,0,0,1000).sector==0);
    CHECK(oj::map_guidance(0,0,0,1000,0).sector==2);
    CHECK(oj::map_guidance(0,0,9000,1000,0).sector==0);
    CHECK(oj::map_guidance(0,0,18000,0,1000).sector==4);
    CHECK(oj::map_guidance(0,0,-17999,0,-1000).sector==0);
    CHECK(oj::map_guidance(0,0,0,-1000,1000).sector==7);
    CHECK(oj::map_guidance(0,0,0,0,49).sector==8);
    CHECK(std::abs(oj::map_guidance(-300,-400,0,0,0).metres-5.)<1e-8);
    CHECK(oj::map_guidance(-100000000,-100000000,0,100000000,100000000).metres>2828427.);

    JournalBook canonical;canonical.epoch=3;canonical.revision=7;
    canonical.rows={{{71,10,0},0,QuestPhase::active,true,"Find the shelter","Enter the marked shelter"},
                    {{72,8,0},0,QuestPhase::completed,false,"Previous job","Delivered"},
                    {{73,5,0},0,QuestPhase::failed,false,"Missing supplies","Deadline elapsed"},
                    {{73,5,0},1,QuestPhase::failed,false,"Stage two","Not delivered"}};
    const auto exact=std::make_shared<const JournalBook>(canonical);
    oj::Paged paged;CHECK(paged.update(exact));
    const auto summary=oj::lines(exact,false);
    CHECK(std::any_of(summary.begin(),summary.end(),[](const auto& text){return text.find("Enter the marked shelter")!=std::string::npos;}));
    CHECK(paged.press(jv::Action::toggle)&&paged.visible());
    CHECK(has(paged.page(false,420,12,glyphs),"Missing supplies"));
    CHECK(paged.press(jv::Action::last)&&paged.press(jv::Action::details));
    CHECK(has(paged.page(false,420,12,glyphs),"Not delivered"));
    auto newer=canonical;++newer.revision;newer.rows.back().description="Updated failure";
    CHECK(paged.update(std::make_shared<const JournalBook>(newer)));
    CHECK(has(paged.page(false,420,12,glyphs),"Updated failure"));
    CHECK(paged.update({})&&paged.visible()); // exact live source withdrawn
    const auto awaiting=paged.page(false,420,12,glyphs);
    CHECK(has(awaiting,"Waiting")&&!has(awaiting,"Missing supplies"));
    newer.omitted=1;CHECK(!paged.update(std::make_shared<const JournalBook>(newer)));
    CHECK(has(paged.page(false,420,12,glyphs),"Waiting"));
    newer.omitted=0;CHECK(paged.update(std::make_shared<const JournalBook>(newer)));
    CHECK(paged.press(jv::Action::back)&&!paged.visible());
    paged.clear();CHECK(!paged.visible());
    std::cout<<"Journal view: navigation, resync, localized layout and read-only states passed\n";
}
