#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <vector>
namespace oxrmp {
// Callers rank by a complete deterministic key (distance, unique ID).
// All discarded rows have already been validated; only presentation is capped.
template<class T,class Less=std::less<T>>
void ranked_prefix(std::vector<T>& rows,std::size_t limit,Less less={}){
    const auto count=(std::min)(rows.size(),limit);
    using Difference=typename std::vector<T>::difference_type;
    if(count)std::partial_sort(rows.begin(),rows.begin()+static_cast<Difference>(count),rows.end(),less);
    rows.resize(count);
}
}
