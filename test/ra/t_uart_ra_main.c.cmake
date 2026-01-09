set(ENTRY_TEST_WORKING_DIRECTORY     "${CMAKE_SOURCE_DIR}/test/ra/uart")
set(ENTRY_TEST_ARGS                  "--dev ./uart.pipe --loop 100")
set(ENTRY_TEST_TIMEOUT               "20")
set(ENTRY_TEST_RESOURCE_LOCK         "uart0")
set(ENTRY_TEST_LABELS                "ra,uart")
set(ENTRY_EXTRA_GROUPS               "util_base;engine_min")
set(ENTRY_EXTRA_SOURCES
        "${CMAKE_SOURCE_DIR}/src/ra/uart_ra.c"
)