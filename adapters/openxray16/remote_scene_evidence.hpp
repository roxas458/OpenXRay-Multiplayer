#pragma once
#include "registry_origin.hpp"
#include <memory>
class IGameObject;
namespace oxrmp { class Endpoint; }
namespace oxrmp::remote_scene {
namespace detail {class Book;}
class Evidence final {
    friend class detail::Book;
    std::weak_ptr<const unsigned char> birth_;
    explicit Evidence(const std::shared_ptr<const unsigned char>& birth):birth_(birth){}
public:
    Evidence(const Evidence&)=default;Evidence& operator=(const Evidence&)=default;
};
// Observation only. Even true is NEVER permission to call net_Import or any
// native mutation. No object is spawned, removed, adopted, or owned by this API.
bool matches(const Evidence&,const Endpoint&,const bootstrap::Token&,const registry_origin::Bound&,const IGameObject&) noexcept;
}
