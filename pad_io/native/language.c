#include <stdint.h>
#include <windows.h>

// The language Windows shows its own menus in, without the country.
uint32_t jd_ui_language(void) { return PRIMARYLANGID(GetUserDefaultUILanguage()); }
