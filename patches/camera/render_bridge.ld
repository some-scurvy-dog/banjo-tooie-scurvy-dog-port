/* Accepted M2 code-only placement; guest storage stays in original RDRAM. */
MEMORY { patch : ORIGIN = 0x80801000, LENGTH = 0x7FF000 }
tooie_get_latched_widescreen_settings = 0x8F000020;
tooie_baseline_presentation_settings = 0x8F000024;
tooie_baseline_presentation_publish = 0x8F000028;
tooie_baseline_quiet_talon_trot = 0x8F00002C;
tooie_baseline_trot_toggle = 0x8F000030;
tooie_baseline_first_person_aim = 0x8F000038;
tooie_bridge_required_stop = 0x8F00003C;
tooie_baseline_music_volume = 0x8F000040;
/* E guest frame operation native imports (FRAME_OBSERVER_CONTRACT_01 ledger). These are the existing runtime OSEx
   service (four o32 words a0-a3) and two read-only observations (none; owner key/phase). 0x8F00004C (the retired
   first-submit observer) stays vacant. Native declarations and definitions belong to the native owner. No guest or
   generated provider exists for any. */
osExQueueDisplaylistEvent_recomp = 0x8F000044;
tooie_observe_frame_boundary_recomp = 0x8F000050;
/* Overlay mapping native imports (src/game/adapters.cpp): move completion (o32 words a0 old header, a1 old text, a2 new
   header) and unload prefree unpublication (o32 word a0 header), called by patches/overlay_patches.c. */
tooie_overlay_move_complete_recomp = 0x8F000058;
tooie_overlay_unload_prefree_recomp = 0x8F000060;
/* F3 demand and synchronous player-update sample. */
tooie_details_requested = 0x8F000100;
tooie_details_publish = 0x8F000104;
tooie_read_camera_stick = 0x8F000108;
/* Guest patch image (BK patches/patches.ld form). Code and data are collected by ordinary compiler section names; source
   attributes only add the patch-replacement sections N64Recomp needs. Named state sections (.tooie_*) are ordinary
   initialized data here. The image loads at 0x80801000 through the runtime's patch data copy. .bss is NOLOAD: the
   runtime allocates RDRAM zero-filled (librecomp recomp.cpp: VirtualAlloc MEM_COMMIT / anonymous mmap) and the player
   starts the game once per process, so uninitialized guest data starts at zero. */
SECTIONS {
    /* Replacements of original functions (N64Recomp strict patch mode; force replacements are the same kind here). */
    .recomp_patch : { *(.recomp_patch) *(.recomp_force_patch) } >patch
    .recomp_export : { KEEP(*(.recomp_export)) } >patch
    .recomp_event : { KEEP(*(.recomp_event)) } >patch
    .text : { *(.text .text.*) *(.tooie_*_helpers .baseline_host_helpers .tooie_camera_eligibility) } >patch
    .rodata : { *(.rodata .rodata.*) } >patch
    .data : { *(.data .data.*) *(.tooie_* .baseline_host_state) } >patch
    .bss (NOLOAD) : { *(.bss .bss.* .sbss .sbss.* COMMON) } >patch
    ASSERT(. <= 0x81000000, "guest patch exceeds the reserved range")
    .symtab 0 : { *(.symtab) }
    .strtab 0 : { *(.strtab) }
    .shstrtab 0 : { *(.shstrtab) }
    /* -G0 code has no GP use; the linker's unused MIPS GOT header and ABI notes are not part of the image. */
    /DISCARD/ : {
        *(.got) *(.reginfo) *(.MIPS.abiflags) *(.MIPS.options) *(.pdr)
        *(.comment) *(.note.GNU-stack) *(.gnu.attributes) *(.mdebug*)
    }
}
