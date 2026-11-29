#pragma once
// The selected guest composition. cmake/GuestSources.cmake builds exactly these owners into boot.elf; native code
// that has a branch per owner reads these fixed values. Native code reads no linked guest address.
#define TOOIE_BK_PIPELINE_SELECTED 1u
#define TOOIE_MENU_SELECTED 1u
#define TOOIE_SHADOW_SELECTED 1u
#define TOOIE_CPU625_SECTION_PRESENT 0u
