#include "oxrmp/environment.hpp"
#include <iostream>
#include <limits>
#include "../adapters/openxray16/shelter_capture.hpp"
using namespace oxrmp;
#define CHECK(x) do { if(!(x)){std::cerr<<"line "<<__LINE__<<": " #x "\n";return 1;} }while(false)
int main(){
 EnvironmentState host{};host.level=4;host.revision=1;host.cycle="clear";host.frame_key={5,6};
 host.shelter={ShelterPhase::target,{1200,-40,-3200}};
 std::vector<std::uint8_t> bytes;CHECK(encode_environment(bytes,host));EnvironmentState other{};
 CHECK(decode_environment(bytes.data(),bytes.size(),other)&&other==host);
 for(size_t n=0;n<bytes.size();++n)CHECK(!decode_environment(bytes.data(),n,other));
 auto bad=bytes;bad[bad.size()-13]=3;CHECK(!decode_environment(bad.data(),bad.size(),other));CHECK(other==host);
 bad=bytes;bad.back()=255;CHECK(!decode_environment(bad.data(),bad.size(),other));
 auto copy=host;copy.shelter.phase=ShelterPhase::unlocated;CHECK(!valid_environment(copy));
 copy.shelter.point={0,0,0};CHECK(valid_environment(copy));bytes.clear();CHECK(encode_environment(bytes,copy));
 CHECK(decode_environment(bytes.data(),bytes.size(),other)&&other==copy);bytes.push_back(0);CHECK(!decode_environment(bytes.data(),bytes.size(),other));
 copy.shelter={};CHECK(valid_environment(copy));copy.shelter.phase=static_cast<ShelterPhase>(5);CHECK(!valid_environment(copy));
 copy.shelter={ShelterPhase::target,{0,0,100000001}};CHECK(!valid_environment(copy));
 const auto pos=shelter_position(-12.375f,0.f,1234.5f);CHECK(pos&&(*pos)[0]==-1238&&(*pos)[2]==123450);
 CHECK(!shelter_position(0.f,0.f,std::numeric_limits<float>::infinity()));
 CHECK(!shelter_position(0.f,1000001.f,0.f));
 CHECK(shelter_distance({ShelterPhase::target,{300,400,0}},0,0,0)==5u);
 CHECK(!shelter_distance({},0,0,0)&&!shelter_distance(host.shelter,0,1e9f,0));
 using namespace environment_native;
 struct Task{std::string task,spot;bool active,located;};
 std::vector<Task> tasks{{"hide_from_surge","",false,true},{"other","not_hide_from_surge",true,true}};
 auto capture=[&]{return capture_shelter(tasks,[](const Task& t){return t.active&&named_shelter(t.task,t.spot);},
     [](const Task& t){return t.located?shelter_position(1,2,3):std::nullopt;});};
 CHECK(capture().phase==ShelterPhase::none);tasks[0].active=true;
 CHECK((capture()==ShelterGuide{ShelterPhase::target,{100,200,300}}));
 tasks[0].located=false;CHECK(capture().phase==ShelterPhase::unlocated);
 tasks[1].spot="secondary_task_location_complex_hide_from_surge";CHECK(capture().phase==ShelterPhase::unlocated);
 tasks[0].active=false;CHECK(capture().phase==ShelterPhase::target);
 // A paused or expired weather lease must not keep presenting an old shelter marker.
 EnvironmentMirror mirror;CHECK(mirror.accept(5,host.level,host,1000));CHECK(mirror.sample(5,host.level,1100));
 CHECK(!mirror.sample(5,host.level,3501));CHECK(!mirror.sample(6,host.level,1100));
 host.revision++;host.shelter={};CHECK(mirror.accept(5,host.level,host,3600));
 CHECK(mirror.state()->shelter.phase==ShelterPhase::none);return 0;
}
