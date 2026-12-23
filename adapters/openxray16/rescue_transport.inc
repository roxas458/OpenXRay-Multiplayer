namespace oxrmp::native {
bool rescue_send(std::uint64_t peer,const RescueFrame& f){return shared_campaign()&&endpoint->rescue_send(peer,f);}
std::vector<std::pair<std::uint64_t,RescueFrame>> rescue_take(){decltype(rescue_inbox) r;r.swap(rescue_inbox);return r;}
void rescue_health(std::uint16_t hp){if(shared_campaign())endpoint->rescue_observe_health(hp);}
}
