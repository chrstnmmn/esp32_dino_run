idf_component_register(SRCS
    "main.c"
    "main_game.c"
    "controls.c"
    "display.c"
    "player.c"
    "spike.c"
    "bird.c"
    "spawner.c"
    "title_screen.c"
    "game_over.c"
    "buzzer.c"
    "wifi_app.c"
    "ws_client.c"
    INCLUDE_DIRS "."
    REQUIRES freertos esp_system esp_wifi esp_event esp_websocket_client log esp_driver_gpio esp_driver_ledc esp_timer u8g2 u8g2-hal-esp-idf nvs_flash lwip cjson
)