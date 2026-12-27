// Included only inside the actual authenticated Registry after real stock
// CActor resources, independent bag readback and native descriptor/game
// evidence are installed. The approved invite roster is capacity, NOT the
// enrolled cohort. A new immutable first group contains ONLY actual joined
// rows with signed native role requests and current exact stock kit proof.
bool enroll_remote_first(const checkpoint_transfer::Digest& installed_content){
    if(remote_first_attempted_||!remote_pending_mode_||!gate_ready()||!frame_active_||staging_)return true;
    struct FirstRow {
        Handle handle;Lease lease;checkpoint_transfer::NativeRequest request;
        native_guest_role::Scope role;remote_native_owner_startup::Source source;
        pending_inventory::AuthenticatedFirstCohort::Row trial;
    };
    try{
        std::vector<FirstRow> cohort;
        const auto requests=endpoint_.checkpoint_native_guest_requests();
        if(requests.empty()||requests.size()>bootstrap::max_managed_guests)return true;
        // A returning row never participates in first issuance, even when
        // its old contents happen to coincide with the standard starter.
        for(const auto& item:remote_pending_)if(item){
            const auto request=item->request;const auto lease=item->lease;
            auto* row=static_cast<Row*>(nullptr);
            for(auto& candidate:rows_)if(candidate&&candidate->lease.same_lifetime(lease))row=&*candidate;
            if(!row||!row->remote_prepared||row->remote_prepared->plan.origin!=remote_native_owner_startup::Origin::pristine_first||row->managed)return true;
            const auto h=handle(*row);const auto& member=request.member();
            if(row->remote_prepared->first||row->remote_prepared->plan.expected_revision||
               !remote_stock_ready(h,lease,member))return true;
            // Wait for this exact actual guest's independently acknowledged
            // native actor/game setup. Neither an unused invitation nor a
            // downloaded world or a merely Ready-looking pending body counts.
            const auto role=endpoint_.native_guest_role_request(lease);
            row=find(h);if(!row||!row->remote_prepared||!row->participant)return true;
            const auto actual=native_observation(*row);
            if(!role||!actual||!native_guest_role::valid(*role)||!(role->token==lease.offer().token)||
               role->world!=scope_.world||!(role->identity==native_guest_actor::game_identity(*actual)))return true;
            const auto source=remote_native_owner_startup::inspect(endpoint_,remote_listener_,request,installed_content,true);
            if(!source||source->custody().origin!=remote_native_owner_startup::Origin::pristine_first||
               !source->current(request)||!remote_stock_ready(h,lease,member))return true;
            row=find(h);if(!row||!row->participant||!row->remote_prepared||!row->remote_prepared->bag)return true;
            const auto actor=row->participant->actor_witness(),controller=row->participant->controller_resource_witness();
            const auto bag=row->remote_prepared->bag->pickup_bag();
            if(!actor||!controller||!bag.alive())return true;
            // The actual stock readback has the exact existing standard kit,
            // not a selected recipe supplied by another player. Mark all
            // ownership domains separately for the typed first proof.
            cohort.push_back({h,lease,request,*role,*source,{member,row->remote_prepared->plan.state,row->mark.mark(),*actor,*controller,bag,lease.body_lifetime()}});
        }
        // Every currently joined native-install request must have its own
        // real prepared/role-requested row at this boundary. Do not silently
        // issue a subset while another joined row is still being prepared.
        if(cohort.empty()||cohort.size()!=requests.size())return true;
        for(const auto& request:requests)if(std::count_if(cohort.begin(),cohort.end(),[&](const auto& row){
            return remote_native_owner_startup::same_request(row.request,request);
        })!=1)return true;
        std::sort(cohort.begin(),cohort.end(),[](const auto& a,const auto& b){return a.trial.member.player()<b.trial.member.player();});
        pending_inventory::Roster joined;
        std::vector<pending_inventory::AuthenticatedFirstCohort::Row> trials;
        const auto& original=cohort.front().source;
        const auto& package=original.package();
        const auto directory=original.transfer_directory();
        for(const auto& row:cohort){
            if(!dropin_local::same(row.source.package(),package)||row.source.transfer_directory()!=directory||
               row.source.custody().origin!=remote_native_owner_startup::Origin::pristine_first)return true;
            joined.push_back(row.trial.member);trials.push_back(row.trial);
        }
        if(!pending_inventory::same_roster(joined,joined)||!remote_native_owner_startup::detail::pristine_namespace(directory))return true;
        // This runs synchronously on the actual native owner thread before
        // and after each Store operation. Once the first profile is created
        // the namespace is no longer pristine; recheck the same native
        // writer/rows/stock readback rather than pretending it is empty.
        const auto current=[&]{
            if(!gate_ready()||!remote_pending_mode_||!remote_listener_.alive()||!remote_writer_.alive())return false;
            const auto live=endpoint_.checkpoint_native_guest_requests();
            if(live.size()!=cohort.size())return false;
            for(const auto& entry:cohort){
                if(!entry.source.current(entry.request)||std::count_if(live.begin(),live.end(),[&](const auto& request){
                    return remote_native_owner_startup::same_request(request,entry.request);
                })!=1)return false;
                const auto scope=remote_native_owner_startup::detail::capture_scope(endpoint_,remote_listener_,entry.request,installed_content);
                if(!scope||!entry.source.same_native_writer(*scope)||!remote_stock_ready(entry.handle,entry.lease,entry.trial.member))return false;
                const auto role=endpoint_.native_guest_role_request(entry.lease);
                auto* row=find(entry.handle);
                if(!role||!native_guest_role::valid(*role)||!native_guest_role::same_owner(*role,entry.role)||
                   role->actor_sequence!=entry.role.actor_sequence||role->game_sequence!=entry.role.game_sequence||
                   !row||!row->participant||!row->remote_prepared||row->remote_prepared->first||
                   row->remote_prepared->plan.returning()||row->remote_prepared->plan.expected_revision||
                   !(row->remote_prepared->plan.state==entry.trial.audited)||
                   !row->mark.mark().same(entry.trial.row)||!row->remote_prepared->bag->pickup_bag().same(entry.trial.bag))return false;
                const auto actor=row->participant->actor_witness(),controller=row->participant->controller_resource_witness();
                if(!actor||!controller||!actor->same(entry.trial.actor)||!controller->same(entry.trial.controller))return false;
            }
            return true;
        };
        if(!current())return true;
        pending_inventory::AuthenticatedFirstCohort proof(std::move(trials),current);
        if(!proof.proves(joined,personal::StarterKit::managed_armed))return true;
        // Once the first real write starts, never retry missing group or
        // reuse a stale trial after an interrupted profile prefix.
        remote_first_attempted_=true;
        std::optional<pending_inventory::FirstEnrollment> primary;
        std::vector<std::optional<pending_inventory::FirstEnrollment>> siblings;
        const personal::CheckpointKey key{package.base.level,package.base.receipt,package.base.byte_count};
        const auto group=pending_inventory::prepare(personal::Store(directory.parent_path()),package.target,package.campaign,key,
            joined.front(),pending_inventory::Approval::first,current,true,&primary,personal::StarterKit::managed_armed,
            current,joined,&siblings,&proof);
        if(!group||!primary||siblings.size()+1!=joined.size()||!current())return true;
        if(!pending_inventory::exact_group({personal::Status::restored,*group},joined,true))return true;
        // Each receipt is the real first publication's exact immutable state.
        // Transfer it once to the same actual native stock row; nothing here
        // consumes a gameplay role or advances/overwrites the common save.
        std::vector<std::optional<pending_inventory::FirstEnrollment>> receipts;
        receipts.emplace_back(std::move(*primary));for(auto& receipt:siblings)if(receipt)receipts.emplace_back(std::move(*receipt));
        if(receipts.size()!=cohort.size())return true;
        for(const auto& entry:cohort){
            auto* row=find(entry.handle);const auto* sealed=pending_inventory::select_member(*group,entry.trial.member);
            if(!row||!row->remote_prepared||!sealed||sealed->expected_revision!=1||
               !(sealed->state==row->remote_prepared->plan.state)||
               std::count_if(receipts.begin(),receipts.end(),[&](const auto& receipt){
                   return receipt&&pending_inventory::same(receipt->binding(),entry.trial.member);
               })!=1)return false;
        }
        // All rows passed before any receipt or native plan is changed.
        for(const auto& entry:cohort){
            auto* row=find(entry.handle);const auto* sealed=pending_inventory::select_member(*group,entry.trial.member);
            auto it=std::find_if(receipts.begin(),receipts.end(),[&](const auto& receipt){
                return receipt&&pending_inventory::same(receipt->binding(),entry.trial.member);
            });
            if(!row||!row->remote_prepared||!sealed||it==receipts.end())return false;
            row->remote_prepared->first.emplace(std::move(**it));it->reset();
            row->remote_prepared->plan.expected_revision=sealed->expected_revision;
            row->remote_prepared->plan.origin=remote_native_owner_startup::Origin::returning_checkpoint;
        }
        return true;
    }catch(...){return false;}
}
