find_package(Qt6 REQUIRED COMPONENTS Test)

set(TESTS
        test_categorizer
        test_day_night_cycle
        test_economy_core
        test_economy_scaler
        test_expansion_market_writer
        test_guid
        test_installed_mod
        test_item_filter
        test_launch_parameters
        test_launch_script
        test_market_catalog
        test_prefix_detector
        test_price_calculator
        test_server_directory
        test_service_installer
        test_trader_config
        test_trader_plan
        test_trader_plus_config
        test_types_file
        test_variant_grouper
        test_whitelist
        test_translations
)

foreach (test IN LISTS TESTS)
    add_executable(${test} ${test}.cpp)
    target_link_libraries(${test} PRIVATE dzgen_core Qt::Test)
    add_test(NAME ${test} COMMAND ${test})
endforeach ()

target_compile_definitions(test_translations PRIVATE DZGEN_TRANSLATIONS_DIR="${PROJECT_SOURCE_DIR}/translations")