#include "prepared_guest_body_config.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
using namespace oxrmp::guest_actor::body_config;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("actor config line ")+std::to_string(__LINE__)+": " #x);}while(false)
using Fields=std::map<std::string,std::string>;
const Fields fixture{
    {"ph_box0_center","0,0.87,0"},{"ph_box0_size","0.35,0.87,0.36"},
    {"ph_box1_center","0,0.57,0"},{"ph_box1_size","0.35,0.57,0.36"},
    {"ph_box2_center","0,0.32,0"},{"ph_box2_size","0.35,0.32,0.36"},
    {"ph_mass","81.25"},{"ph_crash_speed_min","12"},{"ph_crash_speed_max","25"},
    {"air_control_param","0.15"},{"jump_speed","7.25"},{"material","creatures\\human"},
    {"actor_restrictor","actor"},{"ph_collision_damage_factor","0.75"},
    {"stalker_restrictor_radius","0.55"},{"stalker_small_restrictor_radius","0.40"},{"medium_monster_restrictor_radius","0.60"}
};
static std::optional<Config> parse(const Fields& f,float shift=.05f){
    return read_actor([&](std::string_view key)->std::optional<std::string_view>{
        const auto i=f.find(std::string(key));return i==f.end()?std::nullopt:std::optional<std::string_view>(i->second);
    },shift);
}
static bool near_value(float a,float b){return std::abs(a-b)<.00001f;}
int main()try{
    const auto c=parse(fixture);CHECK(c);
    CHECK(c->boxes[0].center==Vec3({0,.87f,0})&&c->boxes[0].half==Vec3({.35f,.87f,.36f}));
    CHECK(near_value(c->boxes[0].minimum[1],-.025f)&&near_value(c->boxes[0].maximum[1],1.765f));
    CHECK(near_value(c->standing_radius(),.35f)&&near_value(c->standing_height(),1.79f));
    CHECK(c->mass==81.25f&&c->crash_min==12.f&&c->crash_max==25.f&&c->air_control==.15f&&c->jump_speed==7.25f);
    CHECK(c->collision_damage_factor==.75f&&c->restrictor_radius[0]==.55f&&c->restrictor_radius[1]==.4f&&c->restrictor_radius[2]==.6f);
    CHECK(c->material_name=="creatures\\human"&&c->camera_collision_shift==.05f);
    CHECK(parse(fixture)==c);CHECK(parse(fixture,.08f)!=c);
    // Host's current private observer clearance is .32m radius, 1.65m height.
    // These local stock-like fixture boxes are larger; use actual configured
    // standing dimensions and never treat host's smaller clearance as proof.
    CHECK(!standing_fits_bounds(*c,{0,0,0},{-.32f,-.1f,-.32f},{.32f,1.65f,.32f}));
    CHECK(standing_fits_bounds(*c,{1,2,3},{0,1.99f,2},{2,4,4}));
    CHECK(!standing_fits_bounds(*c,{1,2,3},{0,2.1f,2},{2,4,4}));
    CHECK(!standing_fits_bounds(*c,{1,2,3},{.7f,1.99f,2},{2,4,4}));
    CHECK(!standing_fits_bounds(*c,{1,2,3},{0,1.99f,2},{2,3.7f,4}));
    CHECK(!standing_fits_bounds(*c,{1,std::numeric_limits<float>::quiet_NaN(),3},{0,1.99f,2},{2,4,4}));
    auto f=fixture;for(auto key:{"actor_restrictor","ph_collision_damage_factor","stalker_restrictor_radius","stalker_small_restrictor_radius","medium_monster_restrictor_radius"})f.erase(key);
    const auto opt=parse(f);CHECK(opt&&!opt->collision_damage_factor&&!opt->restrictor_radius[0]&&!opt->restrictor_radius[1]&&!opt->restrictor_radius[2]);
    // Optional absent fields are not replaced with guessed numbers; the
    // caller preserves and proves actual native stock constructor defaults.
    auto bad=[&](const char* key,const char* value){auto v=fixture;v[key]=value;CHECK(!parse(v));};
    for(auto key:{"ph_box0_center","ph_box0_size","ph_box1_center","ph_box1_size","ph_box2_center","ph_box2_size","ph_mass","ph_crash_speed_min","ph_crash_speed_max","air_control_param","jump_speed","material"}){auto v=fixture;v.erase(key);CHECK(!parse(v));}
    bad("ph_box0_size","0.35,0.87");bad("ph_box0_size","0.35,0.87,0.36,1");bad("ph_box0_size","0.35,0.87,0.36 trailing");
    bad("ph_box0_size","0.35,0,0.36");bad("ph_box1_size","-0.1,0.57,0.36");bad("ph_box2_size","nan,0.32,0.36");bad("ph_box0_center","0,1e99,0");
    bad("ph_box0_size","0.7,0.1,0.7");bad("ph_box0_size","1.01,0.87,0.36");bad("ph_mass","0");bad("ph_mass","10000");bad("ph_mass","81x");bad("ph_mass","1e99");
    bad("ph_crash_speed_min","26");bad("ph_crash_speed_max","inf");bad("air_control_param","-1");bad("air_control_param","2");bad("jump_speed","0");
    bad("ph_collision_damage_factor","1.1");bad("stalker_restrictor_radius","0");bad("stalker_small_restrictor_radius","6");bad("actor_restrictor","stalker");bad("actor_restrictor","unknown");bad("material","");
    bad("material","mat\nname");CHECK(!parse(fixture,-.01f));CHECK(!parse(fixture,1.f));
    f=fixture;f["actor_restrictor"]="ACTOR";CHECK(parse(f));
    std::cout<<"PREPARED_GUEST_BODY_CONFIG_OK actual stock local box formula, required values, bounded standing envelope, exact optional presence\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
