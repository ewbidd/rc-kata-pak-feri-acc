idf_component_register(
    SRCS
        "main.c"
        "ssd1306.c"
        "display.c"
        "motor.c"
        "button.c"
        "buzzer.c"
        "espnow_rx.c"
        "settings.c"
        "app.c"
    INCLUDE_DIRS "."
    REQUIRES
        driver
        esp_wifi
        esp_timer
        nvs_flash
)
