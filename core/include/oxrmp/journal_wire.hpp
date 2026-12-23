#pragma once
#include "oxrmp/protocol.hpp"

namespace oxrmp::journal_wire {
inline bool kind(unsigned k){return k==static_cast<unsigned>(Kind::journal_header)||k==static_cast<unsigned>(Kind::journal_row);}
inline Bytes encode_packet(const Message& m){
    if(m.id!=1)return {};
    Bytes b{'O','X',static_cast<std::uint8_t>(wire_version),static_cast<std::uint8_t>(m.kind)};
    auto number=[&](std::uint64_t v,unsigned n){for(unsigned i=0;i<n;++i)b.push_back(static_cast<std::uint8_t>(v>>(8*i)));};
    auto text=[&](const std::string& s){number(s.size(),2);b.insert(b.end(),s.begin(),s.end());};
    number(m.id,8);
    if(m.kind==Kind::journal_header){
        const auto& h=m.journal_header;if(!valid_journal_header(h))return {};
        number(h.level,8);number(h.revision,4);number(h.base,4);number(h.omitted,4);number(h.count,2);number(h.prefix,2);number(h.suffix,2);number(h.epoch,4);
    }else if(m.kind==Kind::journal_row){
        const auto& p=m.journal_piece;if(!valid_journal_piece(p))return {};
        const auto& r=p.row;number(p.level,8);number(p.revision,4);number(p.index,2);
        number(r.key.task,8);number(r.key.received,8);number(r.key.occurrence,2);number(r.objective,2);
        number(static_cast<unsigned>(r.phase),1);number(r.selected?1:0,1);text(r.title);text(r.description);number(p.epoch,4);
    }else return {};
    return b;
}
inline std::optional<Message> decode_packet(const std::uint8_t* d,std::size_t n){
    if(!d||n<12||n>max_packet||d[0]!='O'||d[1]!='X'||d[2]!=wire_version||!kind(d[3]))return {};
    std::size_t i=4;bool ok=true;
    auto number=[&](unsigned width)->std::uint64_t{
        if(width>n-i){ok=false;return 0;}std::uint64_t v=0;
        for(unsigned j=0;j<width;++j)v|=std::uint64_t(d[i++])<<(8*j);
        return v;
    };
    auto text=[&](std::string& out,std::size_t max){
        const auto len=number(2);if(!ok||len>max||len>n-i)return false;
        out.assign(reinterpret_cast<const char*>(d+i),static_cast<std::size_t>(len));i+=len;return true;
    };
    Message m{static_cast<Kind>(d[3]),number(8)};if(m.id!=1)return {};
    if(m.kind==Kind::journal_header){
        auto& h=m.journal_header;h.level=number(8);h.revision=static_cast<std::uint32_t>(number(4));h.base=static_cast<std::uint32_t>(number(4));
        h.omitted=static_cast<std::uint32_t>(number(4));h.count=static_cast<std::uint16_t>(number(2));h.prefix=static_cast<std::uint16_t>(number(2));h.suffix=static_cast<std::uint16_t>(number(2));h.epoch=static_cast<std::uint32_t>(number(4));
        if(!valid_journal_header(h))return {};
    }else{
        auto& p=m.journal_piece;auto& r=p.row;p.level=number(8);p.revision=static_cast<std::uint32_t>(number(4));p.index=static_cast<std::uint16_t>(number(2));
        r.key.task=number(8);r.key.received=number(8);r.key.occurrence=static_cast<std::uint16_t>(number(2));r.objective=static_cast<std::uint16_t>(number(2));
        r.phase=static_cast<QuestPhase>(number(1));const auto flag=number(1);r.selected=flag!=0;
        if(flag>1||!text(r.title,journal_title_max)||!text(r.description,journal_description_max))return {};
        p.epoch=static_cast<std::uint32_t>(number(4));if(!valid_journal_piece(p))return {};
    }
    if(!ok||i!=n)return {};
    return m;
}
}
