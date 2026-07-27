/*
  assets/cards_asset.cpp — lit CARDS.BIN dans un buffer PSRAM (SPIRAM).
*/
#include "assets/cards_asset.h"
#include "render/tarot_render.h"
#include "render/atlas_layout.h"
#include "esp_heap_caps.h"
#include <cstdio>

static uint16_t* s_atlas = nullptr;

const uint16_t* cards_atlas() { return s_atlas; }

bool cards_load(const char* path) {
    const size_t px   = (size_t)tcards::ATLAS_W * tcards::ATLAS_H;   // 403200
    const size_t bytes = px * sizeof(uint16_t);                      // 806400

    if (!s_atlas) {
        s_atlas = (uint16_t*)heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
        if (!s_atlas) {   // repli SRAM interne si pas de PSRAM (peu probable ici)
            s_atlas = (uint16_t*)heap_caps_malloc(bytes, MALLOC_CAP_8BIT);
        }
        if (!s_atlas) { printf("cards_load: alloc %u KO\n", (unsigned)(bytes/1024)); return false; }
    }

    FILE* f = fopen(path, "rb");
    if (!f) { printf("cards_load: fopen %s KO\n", path); return false; }
    size_t rd = fread(s_atlas, 1, bytes, f);
    fclose(f);
    if (rd != bytes) { printf("cards_load: lu %u/%u octets\n", (unsigned)rd, (unsigned)bytes); return false; }

    tarot_render_set_atlas(s_atlas);
    printf("cards_load: atlas %ux%u charge en PSRAM (%u KB)\n",
           tcards::ATLAS_W, tcards::ATLAS_H, (unsigned)(bytes/1024));
    return true;
}

// ---------------------------------------------------------------- ecran-titre
static uint16_t* s_title = nullptr;
static bool      s_title_ok = false;
const uint16_t* title_pixels() { return s_title_ok ? s_title : nullptr; }

bool title_load(const char* path) {
    const size_t bytes = (size_t)320 * 240 * sizeof(uint16_t);   // 153600
    s_title_ok = false;
    if (!s_title) {
        s_title = (uint16_t*)heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
        if (!s_title) s_title = (uint16_t*)heap_caps_malloc(bytes, MALLOC_CAP_8BIT);
        if (!s_title) { printf("title_load: alloc KO\n"); return false; }
    }
    FILE* f = fopen(path, "rb");
    if (!f) { printf("title_load: fopen %s KO\n", path); return false; }
    size_t rd = fread(s_title, 1, bytes, f);
    fclose(f);
    if (rd != bytes) { printf("title_load: lu %u/%u\n", (unsigned)rd, (unsigned)bytes); return false; }
    s_title_ok = true;
    printf("title_load: ecran-titre 320x240 charge (150 KB)\n");
    return true;
}
