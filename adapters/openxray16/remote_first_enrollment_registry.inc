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
        // Wait only on actual authenticated transfer readers, not the
        // approved invitation list. Keep ONE monotonic gather interval even
        // if new readers appear, and proceed on the actual joined cohort
        // at its boundary. No waiting reader becomes a kit/profile here.
        const auto now=std::chrono::steady_clock::now();
        if(!remote_first_wait_started_)remote_first_wait_started_=now;
        if(now<*remote_first_wait_started_)return true;
        const auto readers=endpoint_.attached_checkpoint_transfer_peer_count(remote_listener_);
        const auto elapsed=std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-*remote_first_wait_started_).count());
        if(remote_native_owner_startup::first_cohort_wait(requests.size(),readers,elapsed))return true;
        // A returning row never participates in first issuance, even when
        // its old contents happen to coincide with the standard starter.
        for(const auto& item:remote_pending_)if(item){
            const auto request=item->request;const auto lease=item->lease;
            auto* row=static_cast<Row*>(nullptr);
            for(auto& candidate:rows_)if(candidate&&candidate->lease.same_lifetime(lease))row=&*candidate;
            if(!row||!row->remote_prepared||row->remote_prepared->plan.origin!=remote_native_owner_startup::Origin::pristine_first||row->managed)return true;
            const auto h=handle(*row);const auto& member=request.member();
            if(row->remote_prepared->plan.expected_revision||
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
        if(!pending_inventory::same_roster(joined,joined)||!remote_native_owner_startup::detail::pristine_namespace(directory)||!g_pGameLevel)return true;
        const auto scene_birth=private_route_native::scene_serial(&Level());
        const auto stock_load=managed_scripted_emission::native_load_serial();
        auto& first_bank=remote_live_group_save::first_bank();first_bank.discard_older(stock_load);
        if(!scene_birth||!stock_load||!first_bank.empty())return true; // pristine actual native reader, no prior bank
        // This runs synchronously on the actual native owner thread before
        // and after each Store operation. Once the first profile is created
        // the namespace is no longer pristine; recheck the same native
        // writer/rows/stock readback rather than pretending it is empty.
        const auto current=[&]{
            if(!gate_ready()||!remote_pending_mode_||!remote_listener_.alive()||!remote_writer_.alive()||!g_pGameLevel||
               private_route_native::scene_serial(&Level())!=scene_birth||managed_scripted_emission::native_load_serial()!=stock_load||!first_bank.empty())return false;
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
                   !row||!row->participant||!row->remote_prepared||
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
        if(!group||!primary||siblings.size()+1!=joined.size()){
            // No full actual first proof was issued. An interrupted durable
            // profile prefix is not a second first-enrollment opportunity.
            if(!remote_native_owner_startup::detail::pristine_namespace(directory)){
                Msg("! OXRMP: first private group write interrupted without complete authenticated cohort receipts; native admission withheld");return false;
            }
            return true;
        }
        if(!pending_inventory::exact_group({personal::Status::restored,*group},joined,true))return false;
        // prepare() already rechecked the whole real authenticated cohort
        // after complete immutable disk publication and issued the actual
        // one-use proofs. A subsequent socket timeout cannot erase those
        // historical values. Recheck only the actual independent local
        // stock writer/scene/load for bank custody; no admission privilege.
        const auto sealed_host=party_rollback::host_live_package_proof();
        if(!g_pGameLevel||private_route_native::scene_serial(&Level())!=scene_birth||
           managed_scripted_emission::native_load_serial()!=stock_load||!sealed_host||
           !original.same_native_writer({sealed_host->package,sealed_host->proof,party_rollback::host_package_directory()}))return false;
        // Each receipt is the real first publication's exact immutable state.
        // Keep the entire joined cohort independently of the ephemeral native
        // row/socket: a member who disconnects before activation still owns
        // this exact unused trial. Nothing here consumes a gameplay role.
        std::vector<std::optional<pending_inventory::FirstEnrollment>> receipts;
        receipts.emplace_back(std::move(*primary));for(auto& receipt:siblings)if(receipt)receipts.emplace_back(std::move(*receipt));
        if(receipts.size()!=cohort.size())return false;
        for(const auto& entry:cohort){
            const auto* sealed=pending_inventory::select_member(*group,entry.trial.member);
            if(!sealed||sealed->expected_revision!=1||!(sealed->state==entry.trial.audited)||
               std::count_if(receipts.begin(),receipts.end(),[&](const auto& receipt){
                   return receipt&&pending_inventory::same(receipt->binding(),entry.trial.member);
               })!=1)return false;
        }
        // All issued original values and the same actual reader passed
        // before any proof changes owner. Publish the move-only bank once.
        if(!first_bank.remember_cohort(key,stock_load,*group,receipts))return false;
        for(const auto& entry:cohort){
            auto* row=find(entry.handle);const auto* sealed=pending_inventory::select_member(*group,entry.trial.member);
            if(!row)continue; // actual lost row: its bank receipt survives
            // Mark only the same retained physical stock row returning; this
            // is not a role grant and cannot revive an expired socket. The
            // normal active admission independently revalidates the new or
            // original current signed request and actual native actor.
            if(!row->remote_prepared||!row->remote_prepared->bag||!row->participant||row->managed||!sealed||
               !row->lease.same_lifetime(entry.lease)||!row->mark.mark().same(entry.trial.row)||
               !row->remote_prepared->bag->pickup_bag().same(entry.trial.bag)||
               !(sealed->state==row->remote_prepared->plan.state))return false;
            const auto actor=row->participant->actor_witness(),controller=row->participant->controller_resource_witness();
            if(!actor||!controller||!actor->same(entry.trial.actor)||!controller->same(entry.trial.controller))return false;
            row->remote_prepared->plan.expected_revision=sealed->expected_revision;
            row->remote_prepared->plan.origin=remote_native_owner_startup::Origin::returning_checkpoint;
        }
        // The first complete real group may attach to the original pristine
        // host snapshot without a new writer. Its original verified stock
        // image and same exact local writer proof may now get the same
        // compact historical-load receipt as a later ordinary common save.
        const auto origin_image=dropin_local::detail::load_image(directory,package);
        if(!origin_image||!remote_common_archive::remember(directory,package,origin_image,sealed_host->proof))
            Msg("! OXRMP: first common archive receipt unavailable; historical load requires retained verified export");
        return true;
    }catch(...){return false;}
}
