set(sprout_model "${CMAKE_CURRENT_LIST_DIR}/../../../main")
idf_component_register(
    SRCS "camera.cpp" "wifi_ap.cpp" "${sprout_model}/patch.c"
    INCLUDE_DIRS "." "${sprout_model}"
    EMBED_FILES "${sprout_model}/projection.bin"
    EMBED_TXTFILES "index.html"
    REQUIRES esp_http_server esp_wifi esp_netif esp_event nvs_flash esp_timer lwip
    PRIV_REQUIRES mbedtls esp_driver_gpio espressif__esp32-camera espressif__esp_jpeg bootloader_support espressif__pedestrian_detect)
