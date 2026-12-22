// Display-only native speech reports. Do not feed claims to the dialogue
// state machine: a local conversation is not permission to change host quests.
std::uint32_t local_report_sequence=0;
std::map<std::uint64_t,std::uint32_t> seen_reports;
bool admit_report(Member& member,const Message& m,Clock::time_point now){
    const auto& o=m.observation;
    if(!member.ready||m.id!=member.id||o.level!=level()||o.sequence<=member.last_report_sequence)return false;
    member.last_report_sequence=o.sequence;
    if(!member.sequence||!member.pose.health||now-member.last>std::chrono::seconds(2))return false;
    if(now-member.report_window>=std::chrono::seconds(1)){member.report_window=now;member.report_count=0;}
    return member.report_count++<6;
}
bool receive_report(const Message& m){
    if(!sent_ready||m.observation.level!=level()||m.id==self||!roster.count(m.id))return false;
    auto it=seen_reports.find(m.id);if(it==seen_reports.end()&&seen_reports.size()>=8)return false;
    if(it!=seen_reports.end()&&m.observation.sequence<=it->second)return false;
    seen_reports[m.id]=m.observation.sequence;return true;
}
