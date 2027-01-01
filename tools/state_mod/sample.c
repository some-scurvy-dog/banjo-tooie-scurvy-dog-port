/* BKRecompModTemplate uses weak direct import calls and a retained callback
 * section. RecompModTool records these. The runtime resolves them against
 * the base game ("*") when it links this listener. */
#define BASE_IMPORT __attribute__((noinline, weak, used, section(".recomp_import.*")))

BASE_IMPORT unsigned bt_mod_api_version(void) { return 0; }
BASE_IMPORT void bt_report_state(unsigned ordinal, int previous, int current, unsigned label) {
    (void)ordinal;
    (void)previous;
    (void)current;
    (void)label;
}

__attribute__((retain, section(".recomp_callback.*:bt_state_committed")))
void observe_state(int previous, int current) {
    static unsigned ordinal;
    unsigned api = bt_mod_api_version();
    /* Zero makes an unexpected API visible even if its low bits match. */
    unsigned label = api == 1 ? (api << 16) | SAMPLE_TAG : 0;
    bt_report_state(++ordinal, previous, current, label);
}
