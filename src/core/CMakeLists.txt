add_library(dzgen_core STATIC
        categorizer.cpp
        day_night_cycle.cpp
        economy_core.cpp
        economy_scaler.cpp
        expansion_market_writer.cpp
        guid.cpp
        installed_mod.cpp
        item_filter.cpp
        launch_parameters.cpp
        launch_script.cpp
        market_catalog.cpp
        prefix_detector.cpp
        price_calculator.cpp
        server_directory.cpp
        service_installer.cpp
        trader_config.cpp
        trader_plan.cpp
        trader_plus_config.cpp
        types_file.cpp
        variant_grouper.cpp
        whitelist.cpp
)
target_include_directories(dzgen_core PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(dzgen_core PUBLIC Qt::Core)