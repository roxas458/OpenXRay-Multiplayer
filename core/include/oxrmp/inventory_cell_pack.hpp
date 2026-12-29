#pragma once
#include <array>
#include <cstddef>
#include <optional>
#include <vector>
namespace oxrmp::inventory_cell_pack {
// Closed 7 x 14 original layout, deterministic row, page, cell placement.
// A row is placed only once, never split across pages or hidden by another.
struct Cell{unsigned page{},x{},y{},w{},h{};};
class Pack final{
    std::vector<std::array<bool,98>> pages_{std::array<bool,98>{}};
public:
    std::optional<Cell> add(unsigned w,unsigned h){
        if(!w||!h||w>7||h>14)return {};
        for(unsigned p=0;p<=pages_.size();++p){
            if(p==pages_.size()){if(p>=64)return {};pages_.push_back({});}
            auto& occupied=pages_[p];for(unsigned y=0;y+h<=14;++y)for(unsigned x=0;x+w<=7;++x){
                bool free=true;for(unsigned r=0;r<h;++r)for(unsigned c=0;c<w;++c)if(occupied[(y+r)*7+x+c])free=false;
                if(!free)continue;for(unsigned r=0;r<h;++r)for(unsigned c=0;c<w;++c)occupied[(y+r)*7+x+c]=true;
                return Cell{p,x,y,w,h};}
        }return {};
    }
    std::size_t pages()const noexcept{return pages_.size();}
};
}
