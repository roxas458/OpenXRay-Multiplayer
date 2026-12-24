// Real pinned stock LTX inheritance via IReader/CInifile. None of these
// functor names is invoked or resolved; no retail game files are needed.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "item_script_policy.hpp"
#include <cstdio>
#include <string>
namespace {
int run(){
    constexpr const char* tags[]={"script_binding","custom_data","use1_functor","use2_functor","use3_functor","use4_functor",
        "use1_action_functor","use2_action_functor","use3_action_functor","use4_action_functor"};
    for(auto tag:tags){
        std::string source="[ordinary]\nclass=II_MEDKI\n[parent]\n";source+=tag;
        source+="=local_only\n[medkit]:parent\nclass=II_MEDKI\n";
        IReader text(source.data(),source.size());CInifile cfg(&text,"");
        using oxrmp::item_script_policy::protected_section;
        if(protected_section(&cfg,"ordinary")||!protected_section(&cfg,"missing")||!protected_section(&cfg,"medkit"))return 1;
    }
    std::puts("Stock CInifile: ordinary unflagged, every inherited action/binder/custom-data key protected");return 0;
}
}
int main(){Memory._initialize();const auto ret=run();Memory._destroy();return ret;}
