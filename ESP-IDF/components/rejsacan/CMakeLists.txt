idf_component_register(SRCS "rejsacan_board.c" "rejsacan_can.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_gpio esp_driver_twai esp_timer
                       PRIV_REQUIRES driver)  # Only for its settings, see rejsacan_can.c
