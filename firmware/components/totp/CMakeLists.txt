idf_component_register(
    SRCS "totp.c" "hmac_sha1_mbedtls.c"
    INCLUDE_DIRS "."
    REQUIRES mbedtls
)
