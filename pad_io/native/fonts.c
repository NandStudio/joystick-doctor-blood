#include <stddef.h>
#include <stdint.h>
#include <string.h>

static const uint8_t caprasimo[] = {
#embed "../fonts/Caprasimo-Regular.ttf"
};
static const uint8_t caprasimo_license[] = {
#embed "../fonts/Caprasimo-OFL.txt"
};
static const uint8_t figtree[] = {
#embed "../fonts/Figtree-Regular.ttf"
};
static const uint8_t figtree_semibold[] = {
#embed "../fonts/Figtree-SemiBold.ttf"
};
static const uint8_t figtree_license[] = {
#embed "../fonts/Figtree-OFL.txt"
};

// Copies file `index` into `out` when it fits. Always returns the size of the file, or 0 if there is none.
size_t jd_font_copy(uint32_t index, uint8_t *out, size_t cap) {
    static const struct { const uint8_t *bytes; size_t size; } files[] = {
        { caprasimo, sizeof caprasimo },
        { caprasimo_license, sizeof caprasimo_license },
        { figtree, sizeof figtree },
        { figtree_semibold, sizeof figtree_semibold },
        { figtree_license, sizeof figtree_license },
    };
    if (index >= sizeof files / sizeof files[0]) return 0;
    if (files[index].size <= cap) memcpy(out, files[index].bytes, files[index].size);
    return files[index].size;
}
