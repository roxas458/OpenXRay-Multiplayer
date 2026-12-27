#pragma once
#include <memory>
namespace oxrmp::lifetime {
class Owner;
class Mark final {
    std::weak_ptr<const unsigned char> birth_;
    friend class Owner;
    explicit Mark(const std::shared_ptr<const unsigned char>& p):birth_(p){}
public:
    Mark()=default;
    bool alive()const noexcept{return !birth_.expired();}
    bool same(const Mark& rhs)const noexcept{
        return alive()&&rhs.alive()&&!birth_.owner_before(rhs.birth_)&&!rhs.birth_.owner_before(birth_);
    }
    // Exact weak owner identity for inverse/cleanup only. An expired
    // witness never becomes live authority and empty marks never match.
    bool same_retirement_origin(const Mark& rhs)const noexcept{
        const std::weak_ptr<const unsigned char> empty;
        return (birth_.owner_before(empty)||empty.owner_before(birth_))&&
            !birth_.owner_before(rhs.birth_)&&!rhs.birth_.owner_before(birth_);
    }
};
// Mark cannot lock, extend lifetime or mint authority. Not a network identifier.
class Owner final {
    std::shared_ptr<const unsigned char> birth_=std::make_shared<const unsigned char>(0);
public:
    Owner()=default;Owner(Owner&&)=default;Owner& operator=(Owner&&)=default;
    Owner(const Owner&)=delete;Owner& operator=(const Owner&)=delete;
    Mark mark()const noexcept{return Mark(birth_);}
    void retire()noexcept{birth_.reset();}
};
}
