set(requires rejsacan)
if(IDF_TARGET STREQUAL "esp32")
    list(APPEND requires rejsacan_spp)  # Classic Bluetooth, which the ESP32-S3 does not have
endif()

idf_component_register(SRCS "main.c"
                       PRIV_REQUIRES ${requires})
