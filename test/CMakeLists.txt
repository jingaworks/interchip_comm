# Unit tests for interchip_comm component (host-runnable where possible)
# Requires Unity framework (included via ESP-IDF)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set(TEST_SRCS
        test_cobs.c
        test_protocol.c
    )

    idf_component_register(
        SRCS ${TEST_SRCS}
        INCLUDE_DIRS "."
        REQUIRES unity interchip_comm  # Link to main component
        WHOLE_ARCHIVE
    )
endif()