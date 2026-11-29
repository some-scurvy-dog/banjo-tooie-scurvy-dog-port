// Executes patches/demo_render.c itself, with explicit original-service boundaries.
// The translated model/player fixtures separately check real root/player control
// flow, callback gating, saved results and nesting. This test does not render pixels.
#include "demo_render.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
alignas(16) std::array<unsigned char, 0x100> actor{}, marker{}, animation{};
std::vector<std::string> events;
std::vector<std::pair<int, int>> selectors;
bool has_animation, has_expression, has_list, appearance_clears;
int pose_calls, added_pose_calls, sampled_branch, animated_slot;
int model_token, list_token, sampled_token, pose_token, vertex_token, expression_token;
void expect(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template<class T> void put(std::array<unsigned char, 0x100>& bytes, size_t at, T value) {
    std::memcpy(bytes.data() + at, &value, sizeof(value));
}
void reset() {
    actor.fill(0); marker.fill(0); animation.fill(0);
    put(actor, 0, marker.data());
    put<short>(marker, 0x10, -2);
    put<unsigned short>(marker, 0x14, 0x1234);
    actor[0x9B] = 0x9A;
    events.clear(); selectors.clear();
    has_animation = has_expression = has_list = true;
    appearance_clears = false;
    pose_calls = added_pose_calls = sampled_branch = 0;
    animated_slot = 0x1A5;
    tooie_demo_render_only = 1;
}
void event(const char* name) { events.emplace_back(name); }
}

extern "C" {
void func_8008BEB4(void* p) { expect(p == animation.data() + 0x1C, "sample+1c ABI"); sampled_branch = 1; event("sample1"); }
void func_8008BD94(void* p) { expect(p == animation.data() + 0x1C, "sample+1c ABI"); sampled_branch = 2; event("sample2"); }
void* func_801039E4(void* p) { expect(p == marker.data(), "model marker"); event("model"); return &model_token; }
void func_80103D48(void* p) { expect(p == actor.data(), "begin actor"); event("begin"); }
void func_80103D70(void* p) { expect(p == actor.data(), "end actor"); event("end"); }
void* func_80104248(void* p) { expect(p == actor.data(), "animation actor"); event("animation"); return has_animation ? animation.data() : nullptr; }
void* func_8008AEDC(void* p) { expect(p == animation.data(), "animation control"); event("sample"); return &sampled_token; }
void* func_8008C27C(void* p) { expect(p == &sampled_token, "sample conversion"); event("convert"); return &sampled_token; }
void func_800DF41C(void* p) { expect(p == &sampled_token, "sample stage"); event("sample_stage"); }
void* _suexpression_entrypoint_20(void* p) { expect(p == actor.data(), "expression actor"); event("expression"); return has_expression ? &expression_token : nullptr; }
void _suexpression_entrypoint_19(void* e, void* a) { expect(e == &expression_token && a == actor.data(), "expression begin ABI"); event("expression_begin"); }
void _suexpression_entrypoint_11(void* e, void* a) { expect(e == &expression_token && a == actor.data(), "expression end ABI"); event("expression_end"); }
void* func_800B27E0(void* p) { expect(p == &model_token, "animation model"); event("list"); return has_list ? &list_token : nullptr; }
void func_8008C200(int p, void* l, void* a) { expect(p == -2 && l == &list_token && a == &sampled_token, "signed pose and animation ABI"); ++pose_calls; event("pose"); }
void* func_800AE080(int p) { expect(p == -2, "signed pose getter"); event("pose_get"); return &pose_token; }
void func_800DF72C(void* p) { expect(p == &pose_token, "pose stage"); event("pose_stage"); }
void func_800ADD80(int p, void* l) { expect(p == -2 && l == &list_token, "static pose ABI"); ++added_pose_calls; event("static_pose"); }
void func_800DF410(int v) { expect(v == 0x9A, "alpha preserved"); event("alpha"); }
void func_800DF830(int) { event("depth"); }
void* _subaddieskeleton_entrypoint_4(void* p) { expect(p == actor.data(), "skeleton actor"); event("skeleton"); return &vertex_token; }
void func_800DF738(void* p) { expect(p == &vertex_token, "vertex stage"); event("vertices"); }
void* func_80103CDC(void* a, void* m) { expect(a == actor.data() && m == &model_token, "deform ABI"); event("deform"); return &vertex_token; }
void func_800DF818(void* p) { expect(p == &vertex_token, "deformed stage"); event("deform_stage"); }
void func_80106A98(void* a, void* m) {
    expect(a == actor.data() && m == &model_token, "appearance ABI"); event("appearance");
    if (appearance_clears) { actor[0x7B] &= 0x3F; actor[0x77] &= 0xBF; }
}
void func_800DF744(int slot, int value) { selectors.emplace_back(slot, value); event("selector"); }
int func_800D731C(int v) { expect(v == 0x1234, "animated cache unsigned halfword"); event("texture"); return animated_slot; }
void func_800DF7E8(int v) { expect(v == 0xA5, "animated slot truncates to byte"); event("texture_stage"); }
}

int main() {
    try {
        reset();
        animation[0x38] = 1;
        tooie_demo_animation_prepare(animation.data());
        expect(sampled_branch == 1 && events == std::vector<std::string>{"sample1"}, "sample state1 only");
        events.clear(); animation[0x38] = 7;
        tooie_demo_animation_prepare(animation.data());
        expect(sampled_branch == 2 && events == std::vector<std::string>{"sample2"}, "sample other state only");

        reset();
        put<unsigned int>(actor, 0x74, 1u);
        put<unsigned int>(actor, 0x78, 3u << 9);
        const auto before = actor;
        tooie_demo_actor_predraw(actor.data());
        expect(pose_calls == 1 && added_pose_calls == 0, "animated pose still built");
        expect(selectors == std::vector<std::pair<int,int>>{{1,4},{2,4}}, "existing blink selected without advance");
        expect(actor == before && tooie_demo_render_only == 1, "actor flags and enclosing state unchanged");
        expect(events == std::vector<std::string>{"model","begin","animation","sample2","sample","convert","sample_stage",
            "expression","expression_begin","animation","list","sample","pose","pose_get","pose_stage",
            "expression_end","alpha","depth","skeleton","vertices","appearance","selector","selector","texture","texture_stage","end"},
            "generic render preparation order without a custom event or RNG call");

        reset(); has_animation = false; has_expression = false;
        put<unsigned int>(actor, 0x74, 2u);
        tooie_demo_actor_predraw(actor.data());
        expect(added_pose_calls == 1 && pose_calls == 0 && sampled_branch == 0, "static pose branch");
        expect(selectors == std::vector<std::pair<int,int>>{{1,4},{2,4}}, "closed expression selectors");

        reset(); put<unsigned int>(actor, 0x7C, 0x1000u);
        const auto held = actor;
        tooie_demo_actor_predraw(actor.data());
        expect(sampled_branch == 0 && pose_calls == 0 && actor == held, "held pose omits sample and pose rebuild");

        reset(); appearance_clears = true; actor[0x7B] = 0xD5; actor[0x77] = 0x59;
        const auto appearance_before = actor;
        tooie_demo_actor_predraw(actor.data());
        expect(actor == appearance_before, "appearance fallback does not clear persistent demo flags");

        reset(); has_list = false; animated_slot = 0; put<unsigned int>(actor, 0x70, 0x200000u);
        tooie_demo_actor_predraw(actor.data());
        expect(pose_calls == 0 && added_pose_calls == 0, "no animation list skips pose");
        expect(events.back() == "end", "generic owner closes without an animated texture");
        bool deformed = false;
        for (const auto& e : events) if (e == "deform_stage") deformed = true;
        expect(deformed, "existing deformed vertex preparation retained");
        std::cout << "Demo render preparation: 7 cases passed; original services are controlled boundaries.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
