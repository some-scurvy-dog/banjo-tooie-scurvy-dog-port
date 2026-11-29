# Source-owned render wrapper

The canonical guest module labels the fixed backpack selector `0x621` through the
existing entry-3 / `800DE448` root seam. The original dispatcher, bone emitters,
matrix calculations and display lists remain the producers. Guest C owns the
birth, occurrence, continuity, duplicate and scene policy. Public RT64 groups
carry the resulting fixed WORLD stream.

## Build status

The four `guest/production/` sources are canonical compile roles of
`tools/baseline/guest_build_inputs.py`. `tools/prepare_heap_patch.py` compiles
and links them with the other canonical roles during local generation
(`tools/prepare_codegen.py`, including `--player-inputs`). It validates
each object and the linked `heap.elf` with
`render_wrapper_validator.validate_heap_object`, then calls
`verify_render_wrapper_image.verify`, which checks the generated
`module-semantic.json` against the contract in
`tools/render_wrapper_contract.py`.

The maintained player does not link these objects. From the heap pipeline
it links only `heap.o` (`patches/game/heap.c`); its frame, descriptor and
draw-boundary owners are the selected camera-composition sources listed in
[Architecture](../../docs/ARCHITECTURE.md), section 4.

The earlier production engine that used this module directly
(`TOOIE_BASELINE=OFF`, `TOOIE_NATIVE_HOST`,
`TOOIE_PERSISTENT_RUNTIME_EXPERIMENT`) is retired, and `CMakeLists.txt`
refuses those options. Its native host bridge and checkpoint route are not
part of the player.
