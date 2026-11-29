/* One patch image; only the two named rendering objects add guest storage. */
MEMORY { patch : ORIGIN = 0x80801000, LENGTH = 0x7FF000 }
tooie_get_construction_model_policy = 0x8F000000;
/* 0x8F000004, the retired HUD half-width query, is never reassigned. */
tooie_get_submitted_render_tuple = 0x8F000008;
tooie_wrapper_attachment_begin = 0x8F00000C;
tooie_wrapper_attachment_end = 0x8F000010;
tooie_wrapper_source_span_begin = 0x8F000014;
tooie_wrapper_source_span_end = 0x8F000018;
tooie_get_scene_tuple32 = 0x8F00001C;
tooie_get_latched_widescreen_settings = 0x8F000020;
/* The E42F0 raw-query owner's HUD queries, shared by every HUD owner. */
tooie_get_hud_proportions = 0x8F00006C;
tooie_get_hud_widescreen_enabled = 0x8F000070;
tooie_get_hud_aspect_bits = 0x8F000074;
/* Root-reserved ordinary-only pure actor-distance getter. PROVIDE defines it
   only when the ordinary actor_distance.o references it; never 0x8F000024. */
PROVIDE(tooie_get_latched_actor_distance = 0x8F000064);
/* Root-reserved ordinary-only HUD counter layout getter, defined only when hud_counters.o references it. */
PROVIDE(tooie_get_hud_counter_layout = 0x8F000068);
/* Root-reserved ordinary-only music settings transports, defined only when ordinary_music_volume.o references them. */
PROVIDE(tooie_get_music_volume_percent = 0x8F000078);
PROVIDE(tooie_get_music_volume_generation = 0x8F00007C);
/* Root-reserved ordinary-only camera settings/input value transports, defined only when ordinary_camera_analog.o
   references them; four unique slots after music, never 0x8F000004 or 0x8F000024. */
PROVIDE(tooie_camera_get_analog_enabled = 0x8F000080);
PROVIDE(tooie_camera_get_game_input_disabled = 0x8F000084);
PROVIDE(tooie_camera_get_right_x_bits = 0x8F000088);
PROVIDE(tooie_camera_get_horizontal_inverted = 0x8F00008C);
/* Ordinary-only cutscene host-mirror transports, defined only when ordinary_cutscene.o references them; six unique
   slots after camera inside the cutscene range 0x8F000090..0x8F0000AC, never 0x8F000004 or 0x8F000024. The owner's
   raw wide sample is the shared tooie_get_hud_widescreen_enabled above. */
PROVIDE(tooie_cutscene_mirror_enter = 0x8F000090);
PROVIDE(tooie_cutscene_mirror_exit = 0x8F000094);
PROVIDE(tooie_cutscene_request_skip = 0x8F000098);
PROVIDE(tooie_cutscene_get_pillarbox_available = 0x8F00009C);
PROVIDE(tooie_cutscene_get_active = 0x8F0000A0);
PROVIDE(tooie_cutscene_get_latched_aspect = 0x8F0000A4);
/* Ordinary-only cheats/progression native transports (allocated range 0x8F0000B0..0x8F0000FC), defined only when
   ordinary_cheats.o / ordinary_progression.o reference them; never 0x8F000004, 0x8F000024 or 0x8F000090..0x8F0000AC. */
PROVIDE(tooie_cheats_publish_status = 0x8F0000B0);
PROVIDE(tooie_progression_publish = 0x8F0000B4);
PROVIDE(tooie_progression_get_boss_environment = 0x8F0000B8);
PROVIDE(tooie_progression_egg_callsite_push = 0x8F0000BC);
PROVIDE(tooie_progression_egg_callsite_pop = 0x8F0000C0);
SECTIONS {
    .recomp_patch : { *(.recomp_patch) } >patch
    .tooie_hud_literals ALIGN(4) : { *hud_projection.o(.rodata.cst4) } >patch
    /* The E42F0 owner's own .rodata.cst8 pool. */
    .tooie_hud_literals8 ALIGN(8) : { *hud_projection.o(.rodata.cst8) } >patch
    .tooie_wrapper_literals ALIGN(8) : { *model_nodes.o(.rodata.cst8) } >patch
    .tooie_aspect_literals ALIGN(8) : { *native_aspect_projection.o(.rodata.cst8) } >patch
    /* Ordinary-only measured actor_distance.o 29999.0f pool; no input in canonical links. */
    .tooie_actor_literals ALIGN(4) : { *actor_distance.o(.rodata.cst4) } >patch
    /* Ordinary-only HUD counter and egg cursor pools, one output section per object and entry size; no input in canonical links. */
    .tooie_counter_literals8 ALIGN(8) : { *hud_counters.o(.rodata.cst8) } >patch
    .tooie_counter_literals4 ALIGN(4) : { *hud_counters.o(.rodata.cst4) } >patch
    .tooie_egg_cursor_literals4 ALIGN(4) : { *egg_cursor.o(.rodata.cst4) } >patch
    .tooie_egg_cursor_literals8 ALIGN(8) : { *egg_cursor.o(.rodata.cst8) } >patch
    /* Ordinary-only music f32 pool; no input in canonical links. */
    .tooie_ordinary_music_literals4 ALIGN(4) : { *ordinary_music_volume.o(.rodata.cst4) } >patch
    /* Ordinary-only measured camera 45.0f pool; no input in canonical links. */
    .tooie_ordinary_camera_literals4 ALIGN(4) : { *ordinary_camera_analog.o(.rodata.cst4) } >patch
    /* ordinary_cutscene.o adds code only: no literal pool, jump table or storage section, so any .rodata, data or
       BSS it emitted would land in .forbidden below and refuse the link. */
    /* Ordinary-only cheats/progression operations: each object's one patch-only native-invoked operation in its own
       executable helper section (never .recomp_patch: N64Recomp strict patch mode admits only same-named original
       replacements there). No input in canonical links. They add no literal pool and no guest storage
       (integer-only code with -fno-jump-tables); any .text/.rodata/.data/.bss they emit lands in .forbidden. */
    .tooie_ordinary_cheats_operations ALIGN(4) : { *ordinary_cheats.o(.tooie_ordinary_cheats_operations) } >patch
    .tooie_ordinary_progression_operations ALIGN(4) : { *ordinary_progression.o(.tooie_ordinary_progression_operations) } >patch
    /* O15c ordinary Practice operation: the one patch-only operation of ordinary_practice.o, in its own executable
       helper section. It calls its declared original callees, makes its one declared store and adds no literal
       pool or guest storage. */
    .tooie_ordinary_practice_operations ALIGN(4) : { *ordinary_practice.o(.tooie_ordinary_practice_operations) } >patch
    /* O15 ordinary session reader: the one patch-only operation of ordinary_session.o, in its own executable
       helper section. It reads four original data bytes, calls nothing and adds no literal pool or guest storage. */
    .tooie_ordinary_session_operations ALIGN(4) : { *ordinary_session.o(.tooie_ordinary_session_operations) } >patch
    .tooie_gfx_buffers ALIGN(8) : { *(.tooie_gfx_buffers) } >patch
    .tooie_family_birth_state ALIGN(4) : { *(.tooie_family_birth_state) } >patch
    /* Ordinary-only music storage; no input in canonical links. */
    .tooie_ordinary_music_tracks ALIGN(2) : { *ordinary_music_volume.o(.tooie_ordinary_music_tracks) } >patch
    .tooie_ordinary_music_state ALIGN(4) : { *ordinary_music_volume.o(.tooie_ordinary_music_state) } >patch
    tooie_wrapper_state = ABSOLUTE(tooie_family_birth_state + 804);
    .forbidden : {
        *(.text*) *(.rodata*) *(.srodata*) *(.data*) *(.sdata*)
        *(.bss*) *(.sbss*) *(COMMON) *(.tdata*) *(.tbss*) *(.lit*)
        *(.ctors*) *(.dtors*) *(.init*) *(.fini*) *(.preinit_array*)
    } >patch
    ASSERT(SIZEOF(.recomp_patch) > 0, "missing patch code")
    ASSERT(SIZEOF(.tooie_hud_literals) == 16, "HUD literal extent changed")
    ASSERT(SIZEOF(.tooie_wrapper_literals) == 8, "wrapper literal extent changed")
    ASSERT(SIZEOF(.tooie_aspect_literals) == 24, "aspect literal extent changed")
    ASSERT(SIZEOF(.tooie_actor_literals) == 0 || SIZEOF(.tooie_actor_literals) == 4, "actor literal extent changed")
    /* Refusal bounds from Root's raw release per-object pools; linking may merge entries, so final extents are measured, never pinned here. */
    ASSERT(SIZEOF(.tooie_hud_literals8) > 0 && SIZEOF(.tooie_hud_literals8) <= 48, "HUD projection constant pool outside its raw extent")
    ASSERT(SIZEOF(.tooie_counter_literals8) <= 136, "HUD counter constant pool exceeds its raw extent")
    ASSERT(SIZEOF(.tooie_counter_literals4) <= 4, "HUD counter literal pool exceeds its raw extent")
    ASSERT(SIZEOF(.tooie_egg_cursor_literals4) <= 16, "egg cursor literal pool exceeds its raw extent")
    ASSERT(SIZEOF(.tooie_egg_cursor_literals8) <= 48, "egg cursor constant pool exceeds its raw extent")
    ASSERT((SIZEOF(.tooie_counter_literals8) == 0) == (SIZEOF(.tooie_counter_literals4) == 0) && (SIZEOF(.tooie_counter_literals8) == 0) == (SIZEOF(.tooie_egg_cursor_literals4) == 0) && (SIZEOF(.tooie_counter_literals8) == 0) == (SIZEOF(.tooie_egg_cursor_literals8) == 0), "ordinary HUD literal pools are linked partially")
    ASSERT(SIZEOF(.tooie_gfx_buffers) == 112016, "Gfx pool extent changed")
    ASSERT(SIZEOF(.tooie_family_birth_state) == 1168, "birth object extent changed")
    ASSERT(SIZEOF(.tooie_ordinary_music_literals4) <= 12, "music literal pool exceeds its raw extent")
    ASSERT(SIZEOF(.tooie_ordinary_music_tracks) == 0 || SIZEOF(.tooie_ordinary_music_tracks) == 94, "music track table extent changed")
    ASSERT(SIZEOF(.tooie_ordinary_music_state) == 0 || SIZEOF(.tooie_ordinary_music_state) == 4, "music state extent changed")
    ASSERT((SIZEOF(.tooie_ordinary_music_literals4) == 0) == (SIZEOF(.tooie_ordinary_music_tracks) == 0) && (SIZEOF(.tooie_ordinary_music_literals4) == 0) == (SIZEOF(.tooie_ordinary_music_state) == 0), "ordinary music sections are linked partially")
    ASSERT(SIZEOF(.tooie_ordinary_camera_literals4) == 0 || SIZEOF(.tooie_ordinary_camera_literals4) == 4, "camera literal extent changed")
    ASSERT((SIZEOF(.tooie_ordinary_camera_literals4) == 4) == DEFINED(func_800A4878), "ordinary camera literal pool differs from its owner")
    /* The six cutscene transports are provided exactly when the whole glcut owner is linked: all or none. */
    ASSERT(DEFINED(tooie_cutscene_mirror_enter) == DEFINED(func_80800018_glcutDll) && DEFINED(tooie_cutscene_mirror_exit) == DEFINED(func_80800018_glcutDll) && DEFINED(tooie_cutscene_request_skip) == DEFINED(func_80800018_glcutDll) && DEFINED(tooie_cutscene_get_pillarbox_available) == DEFINED(func_80800018_glcutDll) && DEFINED(tooie_cutscene_get_active) == DEFINED(func_80800018_glcutDll) && DEFINED(tooie_cutscene_get_latched_aspect) == DEFINED(func_80800018_glcutDll), "ordinary cutscene transports differ from their owner")
    /* The two cheats/progression operation sections are one native tick's pair: both empty or both nonzero; each is
       nonzero exactly when its operation and its transports are defined. */
    ASSERT((SIZEOF(.tooie_ordinary_cheats_operations) == 0) == (SIZEOF(.tooie_ordinary_progression_operations) == 0), "ordinary cheats/progression operations are linked partially")
    ASSERT((SIZEOF(.tooie_ordinary_cheats_operations) > 0) == DEFINED(tooie_ordinary_cheats_operate), "ordinary cheats operation section differs from its owner")
    ASSERT((SIZEOF(.tooie_ordinary_progression_operations) > 0) == DEFINED(tooie_ordinary_progression_operate), "ordinary progression operation section differs from its owner")
    ASSERT((SIZEOF(.tooie_ordinary_cheats_operations) > 0) == DEFINED(tooie_cheats_publish_status), "ordinary cheats operation section differs from its publication transport")
    ASSERT((SIZEOF(.tooie_ordinary_progression_operations) > 0) == (DEFINED(tooie_progression_publish) && DEFINED(tooie_progression_get_boss_environment) && DEFINED(tooie_progression_egg_callsite_push) && DEFINED(tooie_progression_egg_callsite_pop)), "ordinary progression operation section differs from its transports")
    /* The session reader answers the cheats tick: it is linked exactly with the cheats/progression pair and is nonzero
       exactly when its operation is defined. */
    ASSERT((SIZEOF(.tooie_ordinary_session_operations) == 0) == (SIZEOF(.tooie_ordinary_cheats_operations) == 0), "ordinary session reader is linked apart from the cheats/progression pair")
    ASSERT((SIZEOF(.tooie_ordinary_session_operations) > 0) == DEFINED(tooie_ordinary_session_operate), "ordinary session operation section differs from its owner")
    /* The Practice operation is linked exactly with the session reader whose queries answer its ticks. */
    ASSERT((SIZEOF(.tooie_ordinary_practice_operations) == 0) == (SIZEOF(.tooie_ordinary_session_operations) == 0), "ordinary practice operation is linked apart from the session reader")
    ASSERT((SIZEOF(.tooie_ordinary_practice_operations) > 0) == DEFINED(tooie_ordinary_practice_operate), "ordinary practice operation section differs from its owner")
    ASSERT(SIZEOF(.forbidden) == 0, "patch image cannot define helpers or runtime data")
    ASSERT(. <= 0x81000000, "patch image exceeds reserved range")
    .rel.recomp_patch 0 : { *(.rel.recomp_patch) }
    .rel.tooie_ordinary_cheats_operations 0 : { *(.rel.tooie_ordinary_cheats_operations) }
    .rel.tooie_ordinary_progression_operations 0 : { *(.rel.tooie_ordinary_progression_operations) }
    .rel.tooie_ordinary_practice_operations 0 : { *(.rel.tooie_ordinary_practice_operations) }
    .rel.tooie_ordinary_session_operations 0 : { *(.rel.tooie_ordinary_session_operations) }
    .symtab 0 : { *(.symtab) }
    .strtab 0 : { *(.strtab) }
    .shstrtab 0 : { *(.shstrtab) }
    /* prepare_heap_patch proves no input GOT/GP dependency before linking.
       LLD's fixed two unused MIPS GOT header entries are not guest storage. */
    /DISCARD/ : {
        *(.got)
        *(.reginfo) *(.MIPS.abiflags) *(.MIPS.options) *(.pdr)
        *(.comment) *(.note.GNU-stack) *(.gnu.attributes) *(.mdebug*)
    }
}
