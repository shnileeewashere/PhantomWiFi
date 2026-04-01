idf_component_register(SRCS "dpp_enrollee_main.c"
                    PRIV_REQUIRES esp_wifi wpa_supplicant nvs_flash esp_driver_gpio
                    INCLUDE_DIRS ".")
