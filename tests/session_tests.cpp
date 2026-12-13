#include "oxrmp/session.hpp"
#include <iostream>
#include <stdexcept>
using namespace oxrmp;
int main() {
    const Profile p{Game::call_of_pripyat, "openxray16", "test-manifest", 1};
    Session s(p, 2);
    int failures = 0;
    auto check = [&](bool ok, const char* label) {
        if (!ok) { std::cerr << "FAIL: " << label << '\n'; ++failures; }
    };
    check(s.join(0,p)==Admission::invalid, "invalid id");
    auto q=p; q.protocol=2;
    check(s.join(1,q)==Admission::incompatible, "protocol mismatch");
    q=p; q.manifest="different";
    check(s.join(1,q)==Admission::incompatible, "manifest mismatch");
    q=p; q.game=Game::clear_sky;
    check(s.join(1,q)==Admission::incompatible, "game mismatch");
    q=p; q.adapter="other";
    check(s.join(1,q)==Admission::incompatible, "adapter mismatch");
    check(s.join(1,p)==Admission::accepted, "join");
    check(s.join(1,p)==Admission::duplicate, "duplicate");
    check(s.join(2,p)==Admission::accepted, "second join");
    check(s.join(3,p)==Admission::full, "capacity");
    check(s.size()==2, "count");
    check(s.leave(1) && !s.leave(1), "leave");
    check(s.join(3,p)==Admission::accepted, "rejoin slot");
    try { Session invalid(p,0); check(false,"zero capacity"); }
    catch (const std::invalid_argument&) {}
    return failures ? 1 : 0;
}
