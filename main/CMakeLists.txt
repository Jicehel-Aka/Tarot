# main/CMakeLists.txt — Tarot de Jicehel
idf_component_register(
    SRCS
        "app_main.cpp"
        "game/tarot_game.cpp"
        "game/tarot_i18n.cpp"
        "render/tarot_render.cpp"
        "assets/cards_asset.cpp"
        # --- briques reprises de pAKAman (core/ + ui/menu) ---
        "core/input.cpp"
        "core/graphics.cpp"
        "core/audio.cpp"
        "core/i18n.cpp"
        "core/settings.cpp"
        "core/sdcard.cpp"
        "ui/menu.cpp"
        "ui/highscores.cpp"       # stub neutre (voir ui/highscores.cpp)
    INCLUDE_DIRS
        "." "core" "game" "assets" "ui" "render"
    REQUIRES
        gamebuino tarot_core tarot_ai
        nvs_flash fatfs esp_timer esp_psram spi_flash driver app_update esp_partition
)
