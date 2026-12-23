namespace oxrmp::native {
bool sync_freeze_travel(const std::vector<std::uint64_t>& peers){return is_host()&&endpoint->freeze_travel(peers);}
void sync_thaw_travel(){if(is_host())endpoint->thaw_travel();}
std::vector<std::uint64_t> sync_members(){return is_host()?endpoint->sync_members():std::vector<std::uint64_t>{};}
bool sync_send(std::uint64_t peer,const SyncFrame& f){return session_ready()&&endpoint->sync_send(peer,f);}
std::vector<std::pair<std::uint64_t,SyncFrame>> sync_take(){decltype(sync_inbox) r;r.swap(sync_inbox);return r;}
void sync_expect_arrival(std::uint64_t level){arrival_level=level;arrival_until=Clock::now()+std::chrono::minutes(3);}
std::uint64_t sync_self(){return session_ready()?endpoint->id():0;}
}
