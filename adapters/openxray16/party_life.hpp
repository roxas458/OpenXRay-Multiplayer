#pragma once
namespace oxrmp::party_life {
// Continuous observations only. A death during seal is kept until the SAME
// transaction arms. Starting dead, a replay, or a gap/new session is not an edge.
struct Window{
    bool watching=false,seen=false,alive=false,pending=false;
    void start() noexcept{*this={};watching=true;}
    void stop() noexcept{*this={};}
    void sample(bool positive) noexcept{
        if(!watching)return;
        if(positive)pending=false;else if(seen&&alive)pending=true;
        seen=true;alive=positive;
    }
    bool take(bool armed) noexcept{
        if(!armed||!watching||!pending||alive)return false;
        pending=false;return true;
    }
};
}
