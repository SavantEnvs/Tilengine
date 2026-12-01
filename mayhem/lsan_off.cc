/* Disable LeakSanitizer at build time (SPEC §6.2 item 15); ASan/UBSan stay on. */
#ifdef __cplusplus
extern "C"
#endif
int __lsan_is_turned_off(void) { return 1; }
