// Leak detection is off for every target (docs/rules/c.md): ASan and UBSan stay fully active.
extern "C" int __lsan_is_turned_off() { return 1; }
