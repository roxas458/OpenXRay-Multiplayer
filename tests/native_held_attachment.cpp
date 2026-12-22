// Exercise the same world attachment projector used by the final xrGame renderable
// using real pinned Fmatrix/Fvector, synthetic bones and no proprietary models.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "held_asset.hpp"
#include "xrCore/FS.h"
#include "xrCore/xrMemory.h"
#include <cstdio>
#include <limits>
using namespace oxrmp::held;
int run() {
    Fmatrix actor,right,other,offset,out;
    actor.rotateY(PI_DIV_2); actor.c.set(13,2,-7);
    right.identity(); right.c.set(0.3f,1.3f,0.2f);
    other.identity(); other.c.set(0.3f,1.3f,0.7f);
    offset.identity(); offset.c.z=0.1f;
    if(!attach_frame(actor,right,other,offset,out)) return 1;
    Fvector expected; Fvector p;p.set(.3f,1.3f,.3f);actor.transform_tiny(expected,p);
    if(!out.c.similar(expected,0.0001f) || !out.k.similar(actor.k,0.0001f)) return 2;
    other.c.set(right.c); if(attach_frame(actor,right,other,offset,out)) return 3;
    other.c.set(right.c);other.c.y+=1; if(attach_frame(actor,right,other,offset,out)) return 4;
    other.c.z+=.2f; right.c.x=std::numeric_limits<float>::quiet_NaN();
    if(attach_frame(actor,right,other,offset,out)) return 5;
    char fixture[]=R"([actor]
weapon_bone0 = wrist
weapon_bone1 = left
weapon_bone2 = finger
[rifle_hud]
a = 1
[rifle]
class = WP_TEST
hud = rifle_hud
visual = dynamics\props\held_rifle.ogf
position = 0,0,0.1
orientation = 0,0,0
hand_dependence = 2
animation_slot = 3
[missing]:rifle
visual = dynamics\props\missing
[pistol]:rifle
hand_dependence = 1
[bad]:rifle
visual = ..\untrusted
)";
    IReader reader(fixture,sizeof(fixture)-1);CInifile cfg(&reader);
    Catalog cat; cat.configure(&cfg,"actor");
    if(cat.anchors[0]!="wrist" || cat.anchors[1]!="left" || cat.anchors[2]!="finger") return 6;
    auto installed=[](const std::string& path){return path=="dynamics\\props\\held_rifle";};
    Asset asset;
    if(!resolve(cat,oxrmp::section_id("rifle"),asset,installed) || asset.one_hand || asset.slot!=3 || !asset.offset.c.similar(Fvector().set(0,0,.1f)))return 7;
    if(!resolve(cat,oxrmp::section_id("pistol"),asset,installed) || !asset.one_hand) return 8;
    for(const char* item:{"bad","missing","not_in_local_ini","actor"}) if(resolve(cat,oxrmp::section_id(item),asset,installed))return 9;
    if(resolve(cat,0,asset,installed))return 10;
    std::puts("native held attachment: animated hand-frame rotation/offset and invalid pose rejection, real INI item/rig selection and refusals passed");
    return 0;
}

int main(){Memory._initialize(); int rc=run(); Memory._destroy(); return rc;}
