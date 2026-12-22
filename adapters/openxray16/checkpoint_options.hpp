#pragma once
#include <cstdlib>
namespace oxrmp::checkpoint_options {
// Local process preference, not controlled by the remote host. Applies only
// to creating extra save files; choosing co-op never overwrites a normal slot.
inline bool& shared() {
    static bool value=[](){const char* env=std::getenv("OXRMP_SHARED_CHECKPOINTS");return !env||env[0]!='0'||env[1]!='\0';}();
    return value;
}
}
