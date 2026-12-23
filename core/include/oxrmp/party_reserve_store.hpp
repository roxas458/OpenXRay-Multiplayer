#pragma once
#include "oxrmp/party_reserve.hpp"
#include <mutex>
namespace oxrmp::reserve {
// ALife load and level teardown may overlap the game-frame lifecycle. Keep a
// loaded blob separate from live object IDs until the next ready host scan.
class Store {
    mutable std::mutex lock_;
    Ledger live_;
    std::string world_;
    std::vector<std::uint8_t> pending_;
    std::uint64_t generation_{};
public:
    void loaded(std::vector<std::uint8_t> chunk){
        std::lock_guard<std::mutex> l(lock_);live_={};world_.clear();pending_=std::move(chunk);++generation_;
    }
    void disconnect(){std::lock_guard<std::mutex> l(lock_);live_={};world_.clear();++generation_;}
    template<class Read> Counts refresh(const std::string& world,Read read){
        std::lock_guard<std::mutex> l(lock_);
        if(world.empty()){live_={};world_.clear();return {};}
        if(world_!=world){live_={};world_=world;++generation_;}
        if(!pending_.empty()){
            live_=decode(pending_.data(),pending_.size(),world).value_or(Ledger{});pending_.clear();
        }
        live_.reconcile(read);return live_.counts();
    }
    bool mark(Item it,JournalKey task){std::lock_guard<std::mutex> l(lock_);return !world_.empty()&&live_.mark(it,task);}
    bool marked(std::uint16_t l)const{std::lock_guard<std::mutex> guard(lock_);return live_.marked(l);}
    bool erase(std::uint16_t l){std::lock_guard<std::mutex> guard(lock_);return live_.erase(l);}
    std::uint64_t generation()const{std::lock_guard<std::mutex> l(lock_);return generation_;}
    std::vector<std::uint8_t> save()const{std::lock_guard<std::mutex> l(lock_);return encode(live_,world_);}
};
inline Store& local_store(){static Store s;return s;}
}
