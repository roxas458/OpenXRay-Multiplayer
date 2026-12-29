#pragma once
#include "oxrmp/remote_native_motion.hpp"
#include "oxrmp/personal_profile.hpp"

// OH1 is a read-only owner-specific inventory edition, separate from OI1
// action receipts. Logical row IDs are meaningful only in THIS exact
// edition and owner role. Never a stock object ID or mutation permission.
namespace oxrmp::remote_native_bag {
namespace nr=native_guest_role;namespace rm=remote_native_motion;namespace c=bootstrap::wire::codec;
using Clock=std::chrono::steady_clock;
constexpr auto provider_ttl=std::chrono::milliseconds(250);
constexpr auto view_ttl=std::chrono::milliseconds(1500);
constexpr auto read_period=std::chrono::milliseconds(750);
struct Image {
    std::uint32_t money{},weight_bits{};
    std::uint16_t hand{},outfit{},detector{};
    std::vector<personal::Item> rows;
    std::uint16_t belt{}; // OH5 native actual Medusa slot, no clock or arbitrary ID
};
inline bool operator==(const Image& a,const Image& b){
    return a.money==b.money&&a.weight_bits==b.weight_bits&&a.hand==b.hand&&a.outfit==b.outfit&&
        a.detector==b.detector&&a.rows==b.rows&&a.belt==b.belt;
}
inline bool valid(const Image& i){
    const float weight=managed_wound::value(i.weight_bits);
    if(!std::isfinite(weight)||weight<0.f||weight>10000.f||
       (weight==0.f&&i.weight_bits)||i.rows.size()>personal::capacity)return false;
    personal::State s;s.money=i.money;s.hand=i.hand;s.outfit=i.outfit;s.detector=i.detector;s.items=i.rows;s.belt=i.belt;
    if(!personal::valid(s))return false;
    // Wear must be the exact observed binary32 native value, not invented
    // from a legacy permille or a guessed item variant.
    unsigned weapons=0,outfits=0;std::array<bool,native_weapon::private_cartridges.size()> ammo{};
    for(const auto& row:i.rows){
        if((personal::weapon_kind(row.kind)||row.kind==personal::Kind::jacket)&&!personal::condition_value(row))return false;
        if(personal::ammo_kind(row.kind)){
            const auto idx=native_weapon::private_cartridge_index(personal::ammo_type(row));if(!idx||ammo[*idx]||row.count>64)return false;ammo[*idx]=true;}
        if(row.native_weapon&&++weapons>8)return false;
        if(row.native_outfit&&++outfits>1)return false; // complete bounded edition, not partial inventory
    }
    return true;
}
// A legacy materialized gear row has no exact bits in its saved/captured
// profile. Publish exact wear ONLY from the two actual native condition
// values, without modifying that profile or granting a new item. Refuse
// any deviation from the already audited materialization.
inline std::optional<personal::Item> observed_gear_row(const personal::Item& row,float local,float server)noexcept{
    if(!personal::weapon_kind(row.kind)&&row.kind!=personal::Kind::jacket)return {};
    const auto materialized=personal::condition_float(row);
    const auto word=personal::condition_word(local);
    if(!materialized||!word||word!=personal::condition_word(server)||word!=personal::condition_word(*materialized))return {};
    auto projected=row;
    if(!(row.kind==personal::Kind::jacket?personal::exact_jacket_condition(projected,local):personal::exact_pm_condition(projected,local))||
       projected.condition!=row.condition)return {};
    return projected;
}
// Compare an independently re-read exact OH image with the actual expected
// profile rows in a stock transfer/withdrawal receipt. Only the absent
// legacy wear word may gain the known original materialized value. All
// metadata, existing exact bits, identities, counts, order and condition
// permille remain necessary; this does not certify a wire-provided row.
inline bool matches_captured_rows(const std::vector<personal::Item>& observed,const std::vector<personal::Item>& expected)noexcept{
    if(observed.size()!=expected.size())return false;
    for(std::size_t n=0;n<expected.size();++n){
        const auto& prior=expected[n];const auto& live=observed[n];
        if((personal::weapon_kind(prior.kind)||prior.kind==personal::Kind::jacket)&&!personal::condition_value(live))return false;
        if(live==prior)continue;
        if(prior.condition_bits)return false;
        const auto wear=personal::condition_value(live);
        if(!wear)return false;
        const auto projected=observed_gear_row(prior,*wear,*wear);
        if(!projected||!(*projected==live))return false;
    }
    return true;
}
inline std::optional<Image> project(const personal::State& s,float weight){
    if(!personal::valid(s)||!s.money||(s.outfit&&!s.native_worn)||(s.belt&&!s.medusa_clock))return {};
    Image i{*s.money,managed_wound::bits(weight),s.hand,s.outfit,s.detector,s.items,s.belt};
    return valid(i)?std::optional<Image>{std::move(i)}:std::nullopt;
}
// Non-wire proof. One mark per actual unit in the native owning ruck,
// grouped by logical row. If a replacement uses the same logical ID and
// identical visible value, its new mark forces a different edition.
struct Unit{std::uint16_t logical{};lifetime::Mark born;};
struct Source {
    Image image;lifetime::Mark bag;std::vector<Unit> units;
    bool valid()const{
        if(!bag.alive()||!remote_native_bag::valid(image)||units.size()>personal::capacity)return false;
        std::size_t n=0;
        for(const auto& row:image.rows){
            const auto count=personal::ammo_kind(row.kind)?1u:unsigned(row.count);
            if(count>units.size()-n)return false;
            for(unsigned k=0;k<count;++k,++n){
                if(units[n].logical!=row.id||!units[n].born.alive()||units[n].born.same(bag))return false;
                for(std::size_t j=0;j<n;++j)if(units[n].born.same(units[j].born))return false;
            }
        }
        return n==units.size();
    }
    bool same(const Source& b)const{
        if(!bag.same(b.bag)||!(image==b.image)||units.size()!=b.units.size())return false;
        for(std::size_t n=0;n<units.size();++n)
            if(units[n].logical!=b.units[n].logical||!units[n].born.same(b.units[n].born))return false;
        return true;
    }
};
class Editions final{
    std::optional<Source> last_;
    std::uint64_t id_{};
public:
    bool observe(const Source& s){
        if(!s.valid())return false;
        if(last_&&last_->same(s))return true;
        if(id_==UINT64_MAX)return false;
        last_=s;++id_;return true;
    }
    std::uint64_t id()const noexcept{return id_;}
    const Source* current()const noexcept{return last_?&*last_:nullptr;}
};
enum class Op:std::uint8_t {subscribe=1,snapshot};
struct Frame {
    Op op;bootstrap::Token checkpoint;std::uint64_t request{},serial{},basis{};
    nr::Frame ack;std::uint64_t edition{};std::uint16_t source_age_ms{};
    std::optional<Image> image;checkpoint_transfer::Digest tag{};
};
inline bool valid(const Frame& f){
    if(!c::token_ok(f.checkpoint)||f.checkpoint==f.ack.scope.token||!f.request||!f.serial||
       !nr::valid(f.ack)||f.ack.op!=nr::Op::acknowledge)return false;
    if(f.op==Op::subscribe)return !f.basis&&!f.edition&&!f.source_age_ms&&!f.image;
    if(f.op!=Op::snapshot||!f.basis)return false;
    return f.image?f.edition&&f.source_age_ms<provider_ttl.count()&&valid(*f.image):!f.edition&&!f.source_age_ms;
}
inline bool follows(const nr::Frame& prior,const nr::Frame& next){
    return nr::follows(prior.scope,next.scope)&&prior.sequence<=next.sequence&&
        prior.solved.role==next.solved.role&&prior.solved.step<=next.solved.step;
}
namespace wire {
constexpr std::size_t header=4+32+8+8+8+nr::wire::size+8+2, image_header=15,row_size=13,weapon_row_size=11,max_weapons=8,outfit_row_size=3,max_outfits=1,ammo_row_size=3,max_ammo=native_weapon::private_cartridges.size(),limit=1199;
static_assert(header+32+image_header+personal::capacity*row_size+1+max_weapons*weapon_row_size+1+max_outfits*outfit_row_size+1+max_ammo*ammo_row_size+2<=limit,"A complete private bag must fit one bounded frame");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='H'&&(d[2]==1||d[2]==2||d[2]==3||d[2]==4||d[2]==5);}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    const auto weapons=f.image?std::count_if(f.image->rows.begin(),f.image->rows.end(),[](const auto& row){return row.native_weapon.has_value();}):0;
    const auto outfits=f.image?std::count_if(f.image->rows.begin(),f.image->rows.end(),[](const auto& row){return row.native_outfit.has_value();}):0;
    const auto ammo=f.image?std::count_if(f.image->rows.begin(),f.image->rows.end(),[](const auto& row){return row.native_ammo.has_value();}):0;
    const bool belt=f.image&&f.image->belt;
    Bytes b{'O','H',std::uint8_t(belt?5:ammo?4:outfits?3:weapons?2:1),std::uint8_t(f.op)};c::put_token(b,f.checkpoint);
    c::put(b,f.request,8);c::put(b,f.serial,8);c::put(b,f.basis,8);
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};
    b.insert(b.end(),ack.begin(),ack.end());c::put(b,f.edition,8);c::put(b,f.source_age_ms,2);
    if(f.image){
        const auto& i=*f.image;c::put(b,i.money,4);c::put(b,i.weight_bits,4);c::put(b,i.hand,2);c::put(b,i.outfit,2);c::put(b,i.detector,2);
        b.push_back(std::uint8_t(i.rows.size()));
        for(const auto& row:i.rows){
            c::put(b,row.id,2);b.push_back(std::uint8_t(row.kind));c::put(b,row.count,2);c::put(b,row.condition,2);
            b.push_back(row.rounds);b.push_back(row.condition_bits?1u:0u);c::put(b,row.condition_bits.value_or(0),4);
        }
        if(belt||ammo||outfits||weapons){
            c::put(b,weapons,1);
            for(const auto& row:i.rows)if(row.native_weapon){const auto& w=*row.native_weapon;
                c::put(b,row.id,2);c::put(b,std::uint16_t(w.section),2);c::put(b,std::uint8_t(w.family),1);
                c::put(b,std::uint8_t(w.slot),1);c::put(b,std::uint8_t(w.ammo),1);c::put(b,w.capacity,1);
                c::put(b,w.addons,1);c::put(b,w.fire_mode,1);c::put(b,w.misfire?1u:0u,1);}
        }
        if(belt||ammo||outfits){
            c::put(b,outfits,1);
            for(const auto& row:i.rows)if(row.native_outfit){c::put(b,row.id,2);c::put(b,std::uint8_t(*row.native_outfit),1);}
        }
        if(belt||ammo){c::put(b,ammo,1);for(const auto& row:i.rows)if(row.native_ammo){c::put(b,row.id,2);c::put(b,std::uint8_t(*row.native_ammo),1);}}
        if(belt)c::put(b,i.belt,2);
    }
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){
    auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),r.token(),r.get(8),r.get(8),r.get(8),{}};
    const auto ack=nr::wire::decode(r.d,nr::wire::size);if(!ack)return {};
    r.d+=nr::wire::size;r.n-=nr::wire::size;f.ack=*ack;f.edition=r.get(8);f.source_age_ms=std::uint16_t(r.get(2));
    if(f.edition){
        if(r.n<image_header+32)return {};
        Image image;image.money=std::uint32_t(r.get(4));image.weight_bits=std::uint32_t(r.get(4));image.hand=std::uint16_t(r.get(2));
        image.outfit=std::uint16_t(r.get(2));image.detector=std::uint16_t(r.get(2));
        const auto count=r.get(1);const bool has_belt=d[2]==5,has_ammo=d[2]==4||has_belt,has_outfits=d[2]==3||has_ammo,has_weapons=d[2]==2||has_outfits;
        if(count>personal::capacity||(!has_weapons?r.n!=count*row_size+32:r.n<count*row_size+33))return {};
        image.rows.reserve(std::size_t(count));
        for(std::size_t k=0;k<count;++k){
            personal::Item row{std::uint16_t(r.get(2)),personal::Kind(r.get(1)),std::uint16_t(r.get(2)),std::uint16_t(r.get(2)),std::uint8_t(r.get(1))};
            const auto exact=r.get(1);const auto bits=std::uint32_t(r.get(4));
            if(exact>1||(!exact&&bits))return {};if(exact)row.condition_bits=bits;
            image.rows.push_back(row);
        }
        if(has_weapons){
            const auto weapons=r.get(1);if((!weapons&&!has_outfits)||weapons>max_weapons||(!has_outfits?r.n!=weapons*weapon_row_size+32:r.n<weapons*weapon_row_size+33))return {};
            std::uint16_t prior=0;
            for(unsigned k=0;k<weapons;++k){
                const auto id=std::uint16_t(r.get(2));if(id<=prior)return {};
                auto row=std::find_if(image.rows.begin(),image.rows.end(),[&](const auto& x){return x.id==id;});
                if(row==image.rows.end()||row->kind!=personal::Kind::weapon||row->native_weapon)return {};
                native_weapon::Record w;w.section=native_weapon::Section(r.get(2));w.family=native_weapon::Family(r.get(1));
                w.slot=native_weapon::Slot(r.get(1));w.ammo=native_weapon::Ammo(r.get(1));w.capacity=std::uint8_t(r.get(1));
                w.addons=std::uint8_t(r.get(1));w.fire_mode=std::uint8_t(r.get(1));const auto jam=r.get(1);if(jam>1)return {};
                w.misfire=jam!=0;if(!native_weapon::valid(w))return {};row->native_weapon=w;prior=id;
            }
        }
        if(has_outfits){
            const auto outfits=r.get(1);if((!outfits&&!has_ammo)||outfits>max_outfits||(!has_ammo?r.n!=outfits*outfit_row_size+32:r.n<outfits*outfit_row_size+33))return {};
            std::uint16_t prior=0;
            for(unsigned k=0;k<outfits;++k){
                const auto id=std::uint16_t(r.get(2));const auto section=personal::OutfitSection(r.get(1));
                if(id<=prior||section!=personal::OutfitSection::sunrise)return {};
                auto row=std::find_if(image.rows.begin(),image.rows.end(),[&](const auto& x){return x.id==id;});
                if(row==image.rows.end()||row->kind!=personal::Kind::jacket||row->native_outfit)return {};
                row->native_outfit=section;prior=id;
            }
        }
        if(has_ammo){
            const auto ammo=r.get(1);if((!ammo&&!has_belt)||ammo>max_ammo||r.n!=ammo*ammo_row_size+32+(has_belt?2u:0u))return {};
            std::uint16_t prior=0;
            for(unsigned k=0;k<ammo;++k){
                const auto id=std::uint16_t(r.get(2));const auto section=native_weapon::Ammo(r.get(1));
                if(id<=prior||!native_weapon::private_cartridge_index(section))return {};
                auto row=std::find_if(image.rows.begin(),image.rows.end(),[&](const auto& x){return x.id==id;});
                if(row==image.rows.end()||row->kind!=personal::Kind::ammo||row->native_ammo)return {};
                row->native_ammo=section;prior=id;
            }
        }
        if(has_belt){if(r.n!=34)return {};image.belt=std::uint16_t(r.get(2));if(!image.belt)return {};}
        f.image=std::move(image);
    }
    if(r.n!=32)return {};
    std::copy(r.d,r.d+32,f.tag.begin());
    if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);
    if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
struct View{std::uint64_t edition{};Image image;std::uint64_t serial{};};
class Mirror final{
    std::optional<View> last_,visible_;
    nr::Frame role_{};
    std::uint64_t serial_{};
    Clock::time_point received_{};
    std::uint16_t source_age_{};
    std::uint64_t prior_serial_{};
    Clock::time_point prior_received_{};
    std::uint16_t prior_age_{};
    void clear_prior()noexcept{prior_serial_=0;prior_received_={};prior_age_=0;}
public:
    bool receive(const Frame& packet,const nr::Frame& ack,Clock::time_point now){
        if(!valid(packet)||packet.op!=Op::snapshot||!follows(packet.ack,ack)||packet.serial<=serial_||
           (serial_&&!follows(role_,packet.ack)))return false;
        if(packet.image){
            if(last_&&(packet.edition<last_->edition||
               (packet.edition==last_->edition&&!(last_->image==*packet.image))))return false;
            if(visible_&&visible_->edition==packet.edition&&visible_->image==*packet.image){
                prior_serial_=visible_->serial;prior_received_=received_;prior_age_=source_age_;
            }else clear_prior();
            last_=View{packet.edition,*packet.image,packet.serial};visible_=last_;
        }else{visible_.reset();clear_prior();} // explicit unavailable is not a known empty bag
        received_=now;source_age_=packet.source_age_ms;role_=packet.ack;serial_=packet.serial;return true;
    }
    void withdraw()noexcept{visible_.reset();clear_prior();}
    std::optional<View> view(const nr::Frame& ack,Clock::time_point now)const{
        if(!visible_||!follows(role_,ack)||now<received_||now-received_+std::chrono::milliseconds(source_age_)>=view_ttl)return {};
        return visible_;
    }
    // Same exact owner scope, same visible edition, and a real previously
    // received signed snapshot. Never rebase an intent onto an unknown
    // replacement just because row indices/edition happen to coincide.
    bool matches(std::uint64_t basis,std::uint64_t edition,const nr::Frame& ack,Clock::time_point now)const{
        const auto current=view(ack,now);if(!current||!basis||current->edition!=edition)return false;
        return current->serial==basis||(prior_serial_==basis&&now>=prior_received_&&
            now-prior_received_+std::chrono::milliseconds(prior_age_)<view_ttl);
    }
};
}
