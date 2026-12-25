idf_component_register(SRCS "main.c" "gfx.c" "keymap.c" "lcd.c" "kbd.c" "audio.c" "store.c" "saver.c"
                       INCLUDE_DIRS "."
                       REQUIRES orrery esp_driver_spi esp_driver_i2c esp_driver_i2s esp_driver_gpio nvs_flash esp_timer)
