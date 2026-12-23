#include "remote_authority_policy.hpp"
#include <cassert>
#include <iostream>
int main(){using namespace oxrmp::native_authority;
    // Ordinary SP/legacy Shared/Free Play all have a local stock Server; MP also stays unchanged.
    assert(world_scripts(true,true) && single_task_update(true,true) && legacy_overlay(true,true));
    assert(world_scripts(false,true) && world_scripts(false,false));
    assert(!single_task_update(false,true) && !legacy_overlay(false,true));
    // A real remote SP client must not run a second host task/script/time authority.
    assert(!world_scripts(true,false) && !single_task_update(true,false) && !legacy_overlay(true,false));
    assert(single_clock_write(true) && !single_clock_write(false));
    std::cout << "REMOTE_AUTHORITY_POLICY_OK\n";
}
