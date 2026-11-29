// Arithmetic coverage of the BK-style aspect contract and its shared helpers (patches/camera/camera_aspect.h, used by
// camera_emitters.c, ui_model_patches.c and transition_patches.c), checked against the host's own settings word and
// aspect ratios (src/game/widescreen.cpp) and RT64's placement: AUTO (rt64_projection_processor.cpp
// adjustProjectionMatrix: the X column, index 0, times source/target, source the 4:3 framebuffer) for a full-width
// view, and the original physical width for a narrower view (framebuffer_renderer.cpp screenScale.x =
// originalWidth / wideWidth; AUTO skipped). The classes themselves (the game's effective wide mode, host width, the
// current view) and the translated emitters are guest code: no guest code, game data or pixels run here.
//
// Reference: the console's own wide mode on a 16:9 television, which stretches the 4:3 frame by 4/3. A presentation
// is equivalent when every point keeps its horizontal angle per screen width: ndc_x * target == console_ndc_x * 16:9.
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <initializer_list>
#include <utility>
#include "widescreen.hpp"
#include "camera_aspect.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}
bool near(double a, double b) { return std::fabs(a - b) <= 2e-6 * std::fmax(1.0, std::fabs(b)); }
constexpr double kNative = 4.0 / 3.0;      // RT64 AUTO source: the 320x240 framebuffer
constexpr double kTv = 16.0 / 9.0;         // the console's wide-mode television
const double kD = double(1.3333334f);      // D_80041710 as the guest reads it
const double kViewWide = (304.0 / 228.0) * kD;  // the game's own wide view aspect (original func_80015D14)
constexpr double kTan = 0.5;               // any tan(fovy/2)

// Transition masks (tooie_aspect_transition_scale, transition_patches.c). Independent expectations, per unit of the
// transition's own scalar s:
//   - mask: BK's transition_scale, shown / (4/3) + 0.1 (BK transition_patches.c gctransition_draw);
//   - hold: the hold draw covers the game's view at scale 1, so E + 0.1;
//   - static falling pieces: the original scalar, model X widened by E (BK's X-only ratio, no margin).
// The game's own view-aspect scalar is A = view aspect * 3/4: func_80800098 makes game = s * A in float. The old
// extension-only result (no margin) must fail the new expectations.
void transition_checks(const char* label, double A, float E, double mask_expected, double hold_expected) {
    char what[240];
    bool mask = true, old_rejected = true, static_x = true, falling_animated = true;
    for (float s : {0.85f, 1.6f, 3.0f, 0.1f}) {
        const float game = s * float(A);
        for (unsigned draw : {TOOIE_TRANSITION_DRAW_MASK_IN, TOOIE_TRANSITION_DRAW_MASK_OUT}) {
            for (unsigned uid : {0x00u, 0x0Au, 0x16u, 0x19u}) {
                const TooieTransitionScale r = tooie_aspect_transition_scale(draw, uid, s, game, E);
                mask = mask && near(r.scale / s, mask_expected) && r.x_cover == 1.0f;
                old_rejected = old_rejected && !near(double(game * E) / s, mask_expected);
            }
        }
        // The static falling pieces keep the game's scalar bit for bit and widen X only.
        for (auto [draw, uid] : {std::pair{TOOIE_TRANSITION_DRAW_MASK_IN, 0x10u},
                                 std::pair{TOOIE_TRANSITION_DRAW_MASK_OUT, 0x11u}}) {
            const TooieTransitionScale r = tooie_aspect_transition_scale(draw, uid, s, game, E);
            // X coverage per own scalar: BK's X-only ratio shown / (4/3), the mask expectation without its margin.
            static_x = static_x && r.scale == game && r.x_cover == E &&
                       near(double(r.scale) * r.x_cover / s, mask_expected - 0.1);
        }
        // A falling-piece uid drawn animated keeps uniform E with no margin.
        for (auto [draw, uid] : {std::pair{TOOIE_TRANSITION_DRAW_MASK_IN, 0x11u},
                                 std::pair{TOOIE_TRANSITION_DRAW_MASK_OUT, 0x10u}}) {
            const TooieTransitionScale r = tooie_aspect_transition_scale(draw, uid, s, game, E);
            falling_animated = falling_animated && r.scale == game * E && r.x_cover == 1.0f &&
                               !near(r.scale / s, mask_expected);
        }
    }
    std::snprintf(what, sizeof what, "%s: animated masks take BK's coverage + 0.1 (%.7f per own scalar)", label,
                  mask_expected);
    check(mask, what);
    std::snprintf(what, sizeof what, "%s: the old extension-only mask scale fails that expectation", label);
    check(old_rejected, what);
    std::snprintf(what, sizeof what, "%s: static 0x10 in / 0x11 out keep the scalar and widen X by E only", label);
    check(static_x, what);
    std::snprintf(what, sizeof what, "%s: falling-piece uids drawn animated keep E without the margin", label);
    check(falling_animated, what);
    bool hold = true;
    for (unsigned uid : {0x00u, 0x0Au, 0x16u}) {
        const TooieTransitionScale r = tooie_aspect_transition_scale(TOOIE_TRANSITION_DRAW_HOLD, uid, 1.0f, 1.0f, E);
        hold = hold && near(r.scale, hold_expected) && r.x_cover == 1.0f && !near(1.0, hold_expected);
    }
    for (unsigned uid : {0x10u, 0x11u}) {
        const TooieTransitionScale r = tooie_aspect_transition_scale(TOOIE_TRANSITION_DRAW_HOLD, uid, 1.0f, 1.0f, E);
        hold = hold && r.scale == 1.0f && r.x_cover == E;
    }
    std::snprintf(what, sizeof what, "%s: hold draws take E + 0.1 (%.7f; old scale 1 rejected), falling-piece holds X only",
                  label, hold_expected);
    check(hold, what);
}
}

int main() {
    using namespace tooie::widescreen;
    configure_profile(true);
    const NativeAspect codes[] = {NativeAspect::Ratio16x9, NativeAspect::Ratio21x9, NativeAspect::Ratio32x9,
                                  NativeAspect::Ratio43x18};
    char what[200];
    for (NativeAspect code : codes) {
        configure_native_aspect(code);
        latch_for_game_start();
        const unsigned settings = latched_settings_word();
        const double target = latched_aspect_ratio();
        const unsigned c = unsigned(code);
        std::snprintf(what, sizeof what, "code %u: guest decode equals the host target %.6f", c, target);
        check(near(tooie_host_width_over_16x9(settings) * kTv, target), what);

        // World raster: any production of the view (camera effects give other aspects: derived/offset inputs, no
        // recognizer) is cancelled by D once and widened by AUTO; it matches the console television presentation.
        bool raster = true;
        for (double effect : {1.0, 0.93, 1.07, 1.25}) {
            const double view = kViewWide * effect;
            const double console_ndc = 1.0 / (kTan * view);
            const double ours = console_ndc * kD * (kNative / target);
            raster = raster && near(ours * target, console_ndc * kTv);
        }
        std::snprintf(what, sizeof what, "code %u: cancel once + AUTO matches the console wide image (4 aspects)", c);
        check(raster, what);

        // Wide loader (DF944): 810/D bounds and the band spread 810/(608*D) place a wide model at p exactly where a
        // wide=0 element at p is (608 bounds), so its screens' models, text and sprites keep one layout; its size w
        // keeps the console's wide shape (810 bounds on the 16:9 television).
        const double half_wide = tooie_aspect_wide_half_width(float(kD));
        const double extension = tooie_aspect_wide_extension(settings);
        const double band = tooie_aspect_wide_band_spread(float(kD));
        bool wide = true;
        for (double p : {0.0, 120.0, -300.0, 590.0}) {
            const double model = (p * band) / half_wide * (kNative / target);
            const double element = p / 608.0 * (kNative / target);  // a wide=0 sprite, text or model at p
            wide = wide && near(model, element);
        }
        for (double w : {16.0, 64.0}) {
            const double ours_x = w / half_wide * (kNative / target), y = w / 456.0;
            const double console_x = w / 810.0;
            wide = wide && near((ours_x * target) / y, (console_x * kTv) / y);
        }
        std::snprintf(what, sizeof what, "code %u: wide models share the wide=0 layout, sizes keep the wide shape", c);
        check(wide, what);

        // HUD item pin (hud_patches.c, E42F0): a left- or right-pinned item's ortho bounds move by half*(F-1),
        // F = target/(4/3), so under AUTO its 4:3 edge lands on the screen edge and every point keeps its 4:3 distance
        // from that edge (the item moves rigidly, as gEXSetRectAlign moves its rectangles).
        bool pin = true;
        const double F = target / kNative;
        for (double half : {608.0, half_wide}) {
            const double shift = tooie_aspect_hud_pin_shift(float(half), settings);
            pin = pin && near(shift, half * (F - 1.0));
            for (double d : {0.0, 30.0, 200.0}) {  // distance from the item's own edge, ortho units
                const double left = ((-half + d) - shift) / half * (kNative / target);
                const double right = ((half - d) + shift) / half * (kNative / target);
                pin = pin && near(left, -1.0 + d / half * (kNative / target)) &&
                      near(right, 1.0 - d / half * (kNative / target));
            }
        }
        std::snprintf(what, sizeof what, "code %u: pinned HUD items meet the screen edge and move rigidly", c);
        check(pin, what);

        // Reticle: E2DF0 scales centre and size by (4/3)/view = 1/D; 608/D bounds + AUTO keep both the off-centre
        // anchor's world direction and the round size, at every target.
        const double half_reticle = tooie_aspect_reticle_half_width(float(kD));
        bool reticle = true;
        for (double q : {0.0, 40.0, -150.0}) {
            const double ndc = (q * (kNative / kViewWide)) / half_reticle * (kNative / target);
            const double world_tan = ndc * kTan * target;                  // presented direction
            const double console_tan = ((q * (kNative / kViewWide)) / 608.0) * kTan * kViewWide;  // console
            reticle = reticle && near(world_tan, console_tan);
        }
        const double size_x = (10.0 * (kNative / kViewWide)) / half_reticle * (kNative / target), size_y = 10.0 / 456.0;
        reticle = reticle && near(size_x * target, size_y);  // physical width == height: round
        std::snprintf(what, sizeof what, "code %u: reticle anchor and size stay correct off centre", c);
        check(reticle, what);

        // Transition masks: incremental coverage target / 16:9 in the presentation class, plus BK's margin. The
        // expected effective scales per own scalar are written out independently: BK's target / (4/3) + 0.1, and
        // E + 0.1 for the hold draws.
        std::snprintf(what, sizeof what, "code %u: transition cover = target / 16:9", c);
        check(near(extension, std::fmax(1.0, target / kTv)), what);
        constexpr double mask_expected[] = {1.4333333333, 1.85, 2.7666666667, 1.8916666667};
        constexpr double hold_expected[] = {1.1, 1.4125, 2.1, 1.44375};
        std::snprintf(what, sizeof what, "code %u in the presentation class", c);
        check(near(mask_expected[c], target / kNative + 0.1), "independent mask expectation is BK's target / (4/3) + 0.1");
        transition_checks(what, kViewWide * 0.75, float(extension), mask_expected[c], hold_expected[c]);
    }
    // The game's own view-aspect factor for the masks (func_80800098: view aspect * 3/4): 4/3 in its wide mode, 1 at
    // its 4:3 view.
    check(near(kViewWide * 0.75, 4.0 / 3.0) && near((304.0 / 228.0) * 0.75, 1.0),
          "transition view-aspect scalar: 4/3 in the game's wide mode, 1 at its 4:3 view");
    // FIT: the live window scale.
    for (const auto& window : {std::pair{2560, 1080}, std::pair{3440, 1440}, std::pair{5120, 1440},
                               std::pair{1920, 1080}}) {
        set_live_aspect_bits(fit_aspect_bits(window.first, window.second));
        std::snprintf(what, sizeof what, "FIT %dx%d: guest decode equals the host target", window.first, window.second);
        check(near(tooie_host_width_over_16x9(latched_settings_word()) * kTv, latched_aspect_ratio()), what);
        const double target = latched_aspect_ratio();
        const float extension = tooie_aspect_wide_extension(latched_settings_word());
        std::snprintf(what, sizeof what, "FIT %dx%d in the presentation class", window.first, window.second);
        transition_checks(what, kViewWide * 0.75, extension, target / kNative + 0.1, std::fmax(1.0, target / kTv) + 0.1);
    }
    // Outside the presentation class (E = 1) BK's margin still applies, as BK applies it at its original aspect:
    //   - the game's 4:3 view (wide off, original-cutscene pillarbox): A = 1, so 1.1, BK's original-aspect scale;
    //   - the game's wide mode without host width, or an inset/split view: the game's own coverage A plus 0.1.
    transition_checks("native 4:3 view outside the class", (304.0 / 228.0) * 0.75, 1.0f, 1.1, 1.1);
    transition_checks("game wide view outside the class", kViewWide * 0.75, 1.0f, 1.4333333333, 1.1);
    transition_checks("inset view outside the class", (200.0 / 150.0) * kD * 0.75, 1.0f, (200.0 / 150.0) * kD * 0.75 + 0.1,
                      1.1);
    // A horizontal split view (304x114 at x 0, either half) spans the full width: the presentation class, so cancel D +
    // AUTO for the world and the reticle and the extended DF944 spread, here at a non-16:9 target (21:9). The view's
    // displayed aspect is (view / D) * (target / (4/3)); the console's is its own view aspect on the 16:9 television.
    {
        configure_native_aspect(NativeAspect::Ratio21x9);
        latch_for_game_start();
        const unsigned settings = latched_settings_word();
        const double target = latched_aspect_ratio();
        const double view = (304.0 / 114.0) * kD, S = view / kNative;
        const double shown = (view / kD) * (target / kNative);  // displayed aspect of the view after cancel + AUTO
        const double console_ndc = 1.0 / (kTan * view), ours_ndc = console_ndc * kD * (kNative / target);
        check(near(ours_ndc * shown, console_ndc * view), "horizontal split at 21:9: cancel once + AUTO keeps angles");
        const double half_wide = tooie_aspect_wide_half_width(float(kD)), band = tooie_aspect_wide_band_spread(float(kD));
        bool ui = true;
        (void)settings;
        (void)S;
        for (double p : {0.0, 120.0, -300.0, 590.0}) {
            ui = ui && near(p * band / half_wide * (kNative / target), p / 608.0 * (kNative / target));
        }
        check(ui, "horizontal split at 21:9: wide models share the wide=0 layout");
        const double e2df0 = kNative / view, half_reticle = tooie_aspect_reticle_half_width(float(kD));
        bool reticle = true;
        for (double q : {0.0, 40.0, -150.0}) {
            const double ours = (q * e2df0) / half_reticle * (kNative / target) * kTan * shown;
            const double console = (q * e2df0) / 608.0 * kTan * view;
            reticle = reticle && near(ours, console);
        }
        const double size_x = (10.0 * e2df0) / half_reticle * (kNative / target), size_y = 10.0 / 456.0;
        reticle = reticle && near(size_x * shown, size_y);
        check(reticle, "horizontal split at 21:9: reticle anchor and size stay correct");
    }
    // Narrower views (vertical split, insets): placed at their original physical width, with no AUTO and no television
    // stretch, so the game's squeeze D must be cancelled on them too. Physical units: NDC times the view's own
    // half-extent in 4:3 frame pixels. The console reference stretches the view's rectangle and content alike, so it
    // keeps view-relative positions and round shapes.
    struct View { double w, h; const char* name; };
    for (const View& v : {View{152.0, 228.0, "vertical split"}, View{200.0, 150.0, "inset"}}) {
        const double view = (v.w / v.h) * kD;  // the game's own view aspect in its wide mode
        // World: cancel D once; a unit square in view space has equal physical width and height. Without the cancel
        // it is squeezed by 1/D.
        const double ndc_x = 1.0 / (kTan * view) * kD, ndc_y = 1.0 / kTan;
        const double ndc_x_uncancelled = 1.0 / (kTan * view);
        std::snprintf(what, sizeof what, "%s: cancelling D keeps world shapes round (uncancelled is 1/D)", v.name);
        check(near(ndc_x * v.w, ndc_y * v.h) && near(ndc_x_uncancelled * v.w * kD, ndc_y * v.h), what);
        // Wide loader: the band spread with 810/D bounds places a wide model where a wide=0 element is (p/608 of the
        // view's half-width), unstretched views included.
        const double half_wide = tooie_aspect_wide_half_width(float(kD)), band = tooie_aspect_wide_band_spread(float(kD));
        bool ui = true;
        for (double p : {0.0, 120.0, -300.0, 590.0}) {
            ui = ui && near(p * band / half_wide, p / 608.0);
        }
        std::snprintf(what, sizeof what, "%s: wide models share the wide=0 layout", v.name);
        check(ui, what);
        // Reticle: E2DF0 scale (4/3)/view for centre and size; 608/D bounds; the corrected world aspect w/h.
        const double e2df0 = kNative / view, half_reticle = tooie_aspect_reticle_half_width(float(kD));
        bool reticle = true;
        for (double q : {0.0, 40.0, -150.0}) {
            const double ours = (q * e2df0) / half_reticle * kTan * (v.w / v.h);  // world direction, corrected view
            const double console = (q * e2df0) / 608.0 * kTan * view;            // world direction on the console
            reticle = reticle && near(ours, console);
        }
        const double size_x = (10.0 * e2df0) / half_reticle, size_y = 10.0 / 456.0;
        reticle = reticle && near(size_x * v.w, size_y * v.h);  // physical width == height
        std::snprintf(what, sizeof what, "%s: reticle anchor and size stay correct", v.name);
        check(reticle, what);
    }
    // The game's own aspect provider is the original func_80015D14 (no host read): the shared game aspect is the same
    // for every host target by construction; only the presentation owners read the settings.
    // Without host width: no extension.
    configure_profile(false);
    latch_for_game_start();
    check(tooie_host_width_over_16x9(latched_settings_word()) == 0.0f &&
          tooie_aspect_wide_extension(latched_settings_word()) == 1.0f, "host width off: no extension");
    std::printf("%s\n", failures ? "camera_aspect: FAILED" : "camera_aspect: ok");
    return failures ? 1 : 0;
}
