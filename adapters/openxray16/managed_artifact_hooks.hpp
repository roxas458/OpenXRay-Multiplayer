#pragma once
class CArtefact;
namespace oxrmp::managed_artifact_world {
// Same native stock scheduler/rare hidden blink distance, only for an
// independently verified current guest cohort and real canonical artifact.
float schedule_scale(const CArtefact&,float stock) noexcept;
bool guest_inside_blink_distance(CArtefact&,float stock_limit) noexcept;
}
