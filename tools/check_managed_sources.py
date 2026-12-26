#!/usr/bin/env python3
"""Read-only source regression suite for the managed CoP developer path.

Does not configure/build CMake, run CTest, launch the game, download data,
modify the pinned engine tree, or dispatch a workflow.
"""
import argparse
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
# Explicit allowlist: don't discover tests dynamically. Other Python tests
# may compile native fixtures, which must be launched by the developer.
CHECKS = (
    ("windows_manual_modes.py", ""),
    ("check_playtest_diagnostics_source.py", ""),
    ("native_host_contact_local_plan.py", ""),
    ("check_contact_resource_parity.py", "positional"),
    ("check_native_contact_canonical_classes.py", "positional"),
    ("windows_legacy_macro_audit.py", ""),
    ("check_managed_initial_pairing.py", ""),
    ("check_managed_menu_inputs.py", ""),
    ("check_explicit_managed_reconnect.py", ""),
    ("check_managed_probe_endurance.py", ""),
    ("check_observer_pairing_retry.py", ""),
    ("check_observer_feedback_crossing.py", ""),
    ("check_managed_host_frame.py", ""),
    ("check_managed_inventory_commands.py", ""),
    ("check_managed_pm_native.py", "positional"),
    ("check_managed_pm_slot.py", "positional"),
    ("check_managed_pm_precision.py", "positional"),
    ("check_managed_guest_projectile_birth.py", "positional"),
    ("check_managed_guest_target_probe.py", "positional"),
    ("check_managed_mutant_condition.py", "positional"),
    ("check_managed_mutant_species.py", "positional"),
    ("check_managed_ordinary_mutant_extension.py", "positional"),
    ("check_managed_ordinary_special_mutant_targets.py", "positional"),
    ("check_managed_mutant_death.py", "positional"),
    ("check_managed_terminal_stock_discharge.py", "positional"),
    ("check_managed_protected_flight.py", "positional"),
    ("check_managed_delayed_flight_contact.py", "positional"),
    ("check_managed_protected_flight_settlement.py", ""),
    ("check_managed_flight_owner.py", ""),
    ("check_managed_antirad_custody.py", "flag"),
    ("check_managed_food_custody.py", "flag"),
    ("check_ground_projection_admission.py", ""),
    ("check_native_ground_timed_source.py", ""),
    ("check_managed_guest_attribution.py", "positional"),
    ("check_managed_discharge_transaction.py", ""),
    ("check_managed_stock_pop_mirror.py", "positional"),
    ("check_managed_controlled_stock_pop.py", "positional"),
    ("check_managed_actual_discharge_source.py", "positional"),
    ("check_managed_held_pm_custody.py", ""),
    ("check_managed_pm_fire_resources.py", "positional"),
    ("check_managed_actor_accuracy.py", "positional"),
    ("check_managed_wound_native.py", "positional"),
    ("check_managed_clock_change.py", "positional"),
    ("check_managed_sleep_native.py", "positional"),
    ("check_managed_metabolism_source.py", "flag"),
    ("check_managed_psy_source.py", "flag"),
    ("check_managed_survival_source.py", "flag"),
    ("check_original_guest_pstor.py", ""),
    ("check_managed_consumable_source.py", "flag"),
    ("check_cop_private_consumables.py", "flag"),
    ("check_managed_terminal_wound_source.py", ""),
    ("check_managed_ruck_layout.py", "flag"),
    ("check_managed_stock_pm.py", "flag"),
    ("check_managed_stock_ammo.py", "flag"),
    ("check_managed_stock_jacket.py", "flag"),
    ("check_managed_stock_echo.py", "positional"),
    ("check_cop_private_equipment.py", "positional"),
    ("check_managed_medusa_source.py", "positional"),
    ("check_managed_echo_active.py", "positional"),
    ("check_managed_echo_drop.py", "positional"),
    ("check_native_jacket_activation.py", ""),
    ("check_managed_pm_reload.py", "flag"),
    ("check_managed_equipment_postcondition.py", ""),
    ("check_managed_view_input.py", ""),
    ("check_managed_health_display.py", ""),
    ("check_managed_psy_display.py", ""),
    ("check_managed_hud_layout.py", ""),
    ("check_managed_medkit.py", "positional"),
    ("check_managed_bandage_treatment.py", "positional"),
    ("check_managed_world_drop.py", "flag"),
    ("check_managed_world_pickup.py", "flag"),
    ("check_managed_box_pickup.py", "flag"),
    ("check_native_expanded_box_activation.py", ""),
    ("check_managed_npc_handoff.py", "flag"),
    ("check_stock_npc_supply_handoff.py", "flag"),
    ("check_paid_npc_handoff.py", ""),
    ("check_paid_direct_info.py", ""),
    ("check_stock_finite_money.py", ""),
    ("check_stock_task_icon.py", "positional"),
    ("check_stock_task_marker.py", "positional"),
    ("check_stock_task_map_grant.py", "positional"),
    ("check_stock_task_map_alias.py", "positional"),
    ("check_native_quest_markers.py", "positional"),
    ("check_managed_party_radar.py", ""),
    ("check_native_player_names.py", ""),
    ("check_managed_dialogue_feed.py", ""),
    ("check_managed_dialogue_paint.py", ""),
    ("check_managed_host_dialogue_speech.py", ""),
    ("check_native_party_sleep.py", ""),
    ("check_native_guest_pickup_transport.py", ""),
    ("check_native_guest_weapon_transport.py", ""),
    ("check_native_guest_action_gap.py", ""),
    ("check_native_guest_fire_contract.py", ""),
    ("check_native_bandage_treatment_transport.py", ""),
    ("check_native_flight_receipt_transport.py", ""),
    ("check_native_extended_supply_transport.py", ""),
    ("check_native_consumption_transport.py", ""),
    ("check_native_gear_box_transport.py", ""),
    ("check_native_jacket_drop_transport.py", ""),
    ("check_native_echo_transport.py", ""),
    ("check_native_echo_drop_transport.py", ""),
    ("check_native_echo_active_transport.py", ""),
    ("check_native_medusa_transport.py", ""),
    ("check_native_echo_active_activation.py", ""),
    ("check_native_echo_drop_activation.py", ""),
    ("check_native_echo_activation.py", ""),
    ("check_native_jacket_drop_activation.py", ""),
    ("check_managed_projectile_damage.py", "positional"),
    ("check_managed_projectile_source.py", "positional"),
    ("check_managed_ai_attention_source.py", "flag"),
    ("check_managed_native_npc_magazine.py", "positional"),
    ("check_managed_ai_shared_sight.py", "positional"),
    ("check_managed_stalker_alias_sight.py", "positional"),
    ("check_managed_melee_focus.py", "positional"),
    ("check_managed_melee_alias_source.py", "positional"),
    ("check_native_host_story_identity.py", "positional"),
    ("check_managed_zone_damage.py", "positional"),
    ("check_managed_zone_geometry.py", "positional"),
    ("check_managed_zone_source.py", "positional"),
    ("check_wfx_edges_source.py", "positional"),
    ("check_native_atmosphere_latest.py", ""),
    ("check_native_idle_particle_source.py", "positional"),
    ("check_native_anomaly_burst_source.py", "positional"),
    ("check_guest_level_modifiers.py", "positional"),
    ("check_shelter_contact_source.py", "positional"),
    ("check_party_lua_api.py", "positional"),
    ("check_scripted_emission.py", "positional"),
    ("check_surge_source_export.py", "positional"),
    ("check_original_surge_task_adapter.py", "positional"),
    ("check_vanilla_cop_surge.py", "positional"),
    ("check_sleep_source_export.py", "positional"),
    ("check_managed_sleep_condition.py", "positional"),
    ("check_managed_sleep_zone_ui.py", "positional"),
    ("check_managed_stamina.py", "positional"),
    ("check_managed_motion_gap.py", "positional"),
    ("check_native_motion_ack_crossing.py", ""),
    ("check_managed_landing.py", "positional"),
    ("check_managed_landing_animation.py", "positional"),
    ("check_managed_sprint.py", "positional"),
    ("check_personal_currency_native.py", "flag"),
    ("check_personal_wounds_source.py", ""),
    ("check_personal_pm_condition_source.py", ""),
    ("check_typed_stock_quest.py", ""),
    ("check_stock_dialogue_conjunction.py", "positional"),
    ("check_stock_task_progress.py", "positional"),
    ("check_stock_story_flag.py", "positional"),
    ("check_stock_story_disable.py", "positional"),
    ("check_stock_story_pair.py", "positional"),
    ("check_stock_story_sequence_replace.py", "positional"),
    ("check_stock_passive_choice_hubs.py", "positional"),
    ("check_stock_terminal_talk_close.py", "positional"),
    ("check_stock_story_sequence.py", "positional"),
    ("check_stock_task_multigive.py", "positional"),
    ("check_stock_grant_prefix.py", "positional"),
    ("check_stock_compound_reward.py", "positional"),
    ("check_stock_compound_handoff.py", ""),
    ("check_dialogue_condition_clock.py", ""),
    ("check_stock_final_receipt_retry.py", ""),
    ("check_managed_sleep_story.py", "positional"),
    ("check_stock_symbolic_info.py", "positional"),
    ("check_stock_task_consequence.py", "positional"),
    ("check_stock_task_multioutputs.py", "positional"),
    ("check_paid_npc_handoff_outputs.py", ""),
    ("check_stock_failure_conjunction.py", "positional"),
    ("check_stock_repeatable_task.py", "positional"),
    ("check_stock_member_predicates.py", "positional"),
    ("check_native_guest_dialogue_deferred.py", ""),
    ("check_native_guest_dialogue_ack_gap.py", ""),
    ("check_native_dialogue_receipt_gap.py", ""),
    ("check_native_dialogue_sync_commit_gap.py", ""),
    ("check_native_dialogue_completion_staging.py", ""),
    ("check_dialogue_inventory_serialization.py", ""),
    ("check_probe_reliable_priority.py", ""),
    ("check_native_combat_relevance.py", ""),
    ("check_native_combat_freshness.py", ""),
    ("check_native_stock_shot_source.py", ""),
    ("check_remote_animation_handover.py", "positional"),
    ("check_scene_motion_burst.py", ""),
    ("check_scene_life_fence.py", ""),
    ("check_native_scene_render_schedule.py", "positional"),
    ("check_native_agent_roster_source.py", ""),
    ("check_native_npc_scene_delivery.py", ""),
    ("check_scene_authoritative_roster.py", ""),
    ("check_native_mutant_gait.py", "positional"),
    ("check_native_creature_cycle.py", "positional"),
    ("check_native_stalker_cycle.py", "positional"),
    ("check_native_stalker_parts.py", "positional"),
    ("check_native_stalker_global.py", "positional"),
    ("check_native_stalker_sight_replication.py", "positional"),
    ("check_stock_npc_firing_pose.py", "positional"),
    ("check_corpse_recipient_scene.py", ""),
    ("check_native_world_props_source.py", "positional"),
    ("check_world_prop_model_catalog.py", "positional"),
    ("check_native_visual_zone_model.py", "positional"),
    ("check_native_jacket_world_view.py", "positional"),
    ("check_managed_jacket_drop.py", "positional"),
    ("check_native_view_subscription_retry.py", ""),
    ("check_native_world_props_transport.py", ""),
    ("check_native_combat_continuity.py", ""),
    ("check_native_reload_phase.py", "positional"),
    ("check_native_reload_mount.py", "positional"),
    ("check_native_weapon_mount.py", "positional"),
    ("check_local_relay_source.py", ""),
    ("check_manual_shared_rejoin.py", "flag"),
    ("check_private_arrival_pin.py", "positional"),
    ("check_managed_returning_source.py", ""),
    ("check_long_managed_rejoin.py", ""),
    ("check_first_managed_enrollment.py", ""),
    ("check_passive_pm_checkpoint.py", ""),
    ("check_cold_shared_rejoin.py", ""),
    ("check_canonical_registry_checkpoint.py", "positional"),
    ("check_dropin_cache_retention.py", ""),
    ("check_observer_journal_supersession.py", ""),
    ("journal_clear_fence.py", ""),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, default=ROOT / "engines/openxray16")
    args = parser.parse_args()
    engine = args.engine.resolve()
    try:
        current = subprocess.check_output(
            ["git", "-C", str(engine), "rev-parse", "HEAD"], text=True
        ).strip()
    except (OSError, subprocess.CalledProcessError):
        parser.error("Initialize the pinned OpenXRay submodule manually first.")
    if current != PIN:
        parser.error(f"Expected pinned source {PIN}; found {current}.")
    if subprocess.check_output(
        ["git", "-C", str(engine), "status", "--porcelain", "--untracked-files=no"],
        text=True,
    ).strip():
        parser.error("Run source checks against the unmodified pinned checkout.")
    failed = []
    for name, mode in CHECKS:
        command = [sys.executable, "-B", str(ROOT / "tests" / name)]
        if mode == "flag":
            command += ["--engine", str(engine)]
        elif mode == "positional":
            command += [str(engine)]
        print(f"\n[SOURCE] {name}", flush=True)
        if subprocess.run(command, cwd=ROOT, check=False).returncode:
            failed.append(name)
    print(f"\nManaged source checks: {len(CHECKS)-len(failed)}/{len(CHECKS)} passed.")
    print("No native compilation, network runtime, or gameplay was tested.")
    if failed:
        print("Failed: " + ", ".join(failed), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
