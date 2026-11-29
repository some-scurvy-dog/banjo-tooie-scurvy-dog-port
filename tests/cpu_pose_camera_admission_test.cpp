#include "model_camera_policy.hpp"

#include <cassert>

// Host-fact composition of the shared-camera policy. Its game-state part (level, player file or recorded demo, game
// type) is the guest session reader's answer; ordinary_session_operation_test checks that answer, and this whole
// composition, against the retired native predicate.
int main() {
    using tooie::model_interpolation::CameraPolicyContext;
    using tooie::model_interpolation::interpolate_cpu_pose_camera;
    const CameraPolicyContext gameplay{.shared_camera_session = true, .map_available = true};
    assert(interpolate_cpu_pose_camera(gameplay));

    auto context = gameplay;
    context.shared_camera_session = false;
    assert(!interpolate_cpu_pose_camera(context));
    context = gameplay;
    context.title_character_draw = true;
    assert(!interpolate_cpu_pose_camera(context));
    context = gameplay;
    context.cutscene = true;
    assert(interpolate_cpu_pose_camera(context));
    context.original_cutscene_motion = true;
    assert(!interpolate_cpu_pose_camera(context));
    context.cutscene = false;
    assert(interpolate_cpu_pose_camera(context));
    context.cutscene = true;
    context.original_cutscene_motion = false;
    context.title_character_draw = true;
    assert(!interpolate_cpu_pose_camera(context));
    context = gameplay;
    context.scene_activation = true;
    assert(!interpolate_cpu_pose_camera(context));
    context = gameplay;
    context.map_available = false;
    assert(!interpolate_cpu_pose_camera(context));
}
