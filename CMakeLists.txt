cmake_minimum_required(VERSION 4.4)
project(dzgen VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg Test LinguistTools)

add_library(dzgen_core STATIC
        src/core/guid.h
        src/core/guid.cpp
        src/core/day_night_cycle.h
        src/core/day_night_cycle.cpp
        src/core/server_directory.h
        src/core/server_directory.cpp
        src/core/whitelist.h
        src/core/whitelist.cpp
        src/core/economy_core.h
        src/core/economy_core.cpp
        src/core/types_file.h
        src/core/types_file.cpp
        src/core/categorizer.h
        src/core/categorizer.cpp
        src/core/market_catalog.h
        src/core/market_catalog.cpp
        src/core/item_filter.h
        src/core/item_filter.cpp
        src/core/prefix_detector.h
        src/core/prefix_detector.cpp
        src/core/variant_grouper.h
        src/core/variant_grouper.cpp
        src/core/price_calculator.h
        src/core/price_calculator.cpp
        src/core/expansion_market_writer.h
        src/core/expansion_market_writer.cpp
        src/core/trader_plan.h
        src/core/trader_plan.cpp
        src/core/installed_mod.h
        src/core/installed_mod.cpp
        src/core/launch_parameters.h
        src/core/launch_parameters.cpp
        src/core/launch_script.h
        src/core/launch_script.cpp
        src/core/service_installer.h
        src/core/service_installer.cpp
        src/core/trader_config.h
        src/core/trader_config.cpp
        src/core/trader_plus_config.h
        src/core/trader_plus_config.cpp
)
target_include_directories(dzgen_core PUBLIC src)
target_link_libraries(dzgen_core PUBLIC Qt::Core)

add_executable(dzgen
        src/main.cpp
        src/gui/app_settings.h
        src/gui/app_settings.cpp
        src/gui/icons.h
        src/gui/icons.cpp
        src/gui/main_window.h
        src/gui/main_window.cpp
        src/gui/widgets/alert.h
        src/gui/widgets/alert.cpp
        src/gui/widgets/card.h
        src/gui/widgets/card.cpp
        src/gui/pages/server_picker_page.h
        src/gui/pages/server_picker_page.cpp
        src/gui/pages/overview_page.h
        src/gui/pages/overview_page.cpp
        src/gui/pages/guid_page.h
        src/gui/pages/guid_page.cpp
        src/gui/pages/day_night_page.h
        src/gui/pages/day_night_page.cpp
        src/gui/pages/trader_page.h
        src/gui/pages/trader_page.cpp
        src/gui/pages/launch_page.h
        src/gui/pages/launch_page.cpp
        src/gui/pages/settings_page.h
        src/gui/pages/settings_page.cpp
        src/gui/dialogs/service_dialog.h
        src/gui/dialogs/service_dialog.cpp
        src/gui/widgets/toggle.h
        src/gui/widgets/toggle.cpp
        src/gui/widgets/code_block.h
        src/gui/widgets/code_block.cpp
        src/gui/widgets/reorder_table.h
        src/gui/widgets/reorder_table.cpp
        src/gui/widgets/divider.h
        src/gui/widgets/divider.cpp
        src/gui/widgets/field.h
        src/gui/widgets/field.cpp
        src/gui/widgets/info_box.h
        src/gui/widgets/info_box.cpp
        src/gui/widgets/page_header.h
        src/gui/widgets/page_header.cpp
        src/gui/widgets/pattern_input.h
        src/gui/widgets/pattern_input.cpp
        src/cli/command_line.h
        src/cli/command_line.cpp
        src/cli/kd/bar.cpp
        src/cli/kd/bar.h
        src/cli/kd/choice_prompt.cpp
        src/cli/kd/choice_prompt.h
        src/cli/kd/confirm.cpp
        src/cli/kd/confirm.h
        src/cli/kd/filter_select.cpp
        src/cli/kd/filter_select.h
        src/cli/kd/help_formatter.cpp
        src/cli/kd/help_formatter.h
        src/cli/kd/input.cpp
        src/cli/kd/input.h
        src/cli/kd/logo.h
        src/cli/kd/multi_progress.cpp
        src/cli/kd/multi_progress.h
        src/cli/kd/multi_select.cpp
        src/cli/kd/multi_select.h
        src/cli/kd/output.cpp
        src/cli/kd/output.h
        src/cli/kd/progress.cpp
        src/cli/kd/progress.h
        src/cli/kd/prompt.cpp
        src/cli/kd/prompt.h
        src/cli/kd/select.cpp
        src/cli/kd/select.h
        src/cli/kd/spinner.cpp
        src/cli/kd/spinner.h
        src/cli/kd/steps.cpp
        src/cli/kd/steps.h
        src/cli/kd/style.cpp
        src/cli/kd/style.h
        src/cli/kd/table.cpp
        src/cli/kd/table.h
        src/cli/kd/terminal.cpp
        src/cli/kd/terminal.h
        src/cli/kd/text.cpp
        src/cli/kd/text.h
        src/cli/kd/texts.cpp
        src/cli/kd/texts.h
        src/cli/kd/theme.h
)
target_compile_definitions(dzgen PRIVATE DZGEN_VERSION="${PROJECT_VERSION}")
target_link_libraries(dzgen PRIVATE dzgen_core Qt::Gui Qt::Widgets Qt::Svg)

file(GLOB DZGEN_ICONS CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} assets/icons/*.svg)
qt_add_resources(dzgen "dzgen_logo" PREFIX "/" BASE assets FILES assets/dzgen_logo.svg)
qt_add_resources(dzgen "dzgen_icons" PREFIX "/" BASE assets FILES ${DZGEN_ICONS})
qt_add_resources(dzgen "dzgen_styles" PREFIX "/" BASE resources FILES resources/styles/kd-ui.qss resources/styles/check.svg)

qt_add_translations(TARGETS dzgen SOURCE_TARGETS dzgen dzgen_core TS_FILES translations/dzgen_de.ts translations/dzgen_en.ts)

enable_testing()

add_executable(test_guid tests/test_guid.cpp)
target_link_libraries(test_guid PRIVATE dzgen_core Qt::Test)
add_test(NAME test_guid COMMAND test_guid)

add_executable(test_day_night_cycle tests/test_day_night_cycle.cpp)
target_link_libraries(test_day_night_cycle PRIVATE dzgen_core Qt::Test)
add_test(NAME test_day_night_cycle COMMAND test_day_night_cycle)

add_executable(test_server_directory tests/test_server_directory.cpp)
target_link_libraries(test_server_directory PRIVATE dzgen_core Qt::Test)
add_test(NAME test_server_directory COMMAND test_server_directory)

add_executable(test_whitelist tests/test_whitelist.cpp)
target_link_libraries(test_whitelist PRIVATE dzgen_core Qt::Test)
add_test(NAME test_whitelist COMMAND test_whitelist)

add_executable(test_economy_core tests/test_economy_core.cpp)
target_link_libraries(test_economy_core PRIVATE dzgen_core Qt::Test)
add_test(NAME test_economy_core COMMAND test_economy_core)

add_executable(test_types_file tests/test_types_file.cpp)
target_link_libraries(test_types_file PRIVATE dzgen_core Qt::Test)
add_test(NAME test_types_file COMMAND test_types_file)

add_executable(test_categorizer tests/test_categorizer.cpp)
target_link_libraries(test_categorizer PRIVATE dzgen_core Qt::Test)
add_test(NAME test_categorizer COMMAND test_categorizer)

add_executable(test_market_catalog tests/test_market_catalog.cpp)
target_link_libraries(test_market_catalog PRIVATE dzgen_core Qt::Test)
add_test(NAME test_market_catalog COMMAND test_market_catalog)

add_executable(test_item_filter tests/test_item_filter.cpp)
target_link_libraries(test_item_filter PRIVATE dzgen_core Qt::Test)
add_test(NAME test_item_filter COMMAND test_item_filter)

add_executable(test_prefix_detector tests/test_prefix_detector.cpp)
target_link_libraries(test_prefix_detector PRIVATE dzgen_core Qt::Test)
add_test(NAME test_prefix_detector COMMAND test_prefix_detector)

add_executable(test_variant_grouper tests/test_variant_grouper.cpp)
target_link_libraries(test_variant_grouper PRIVATE dzgen_core Qt::Test)
add_test(NAME test_variant_grouper COMMAND test_variant_grouper)

add_executable(test_price_calculator tests/test_price_calculator.cpp)
target_link_libraries(test_price_calculator PRIVATE dzgen_core Qt::Test)
add_test(NAME test_price_calculator COMMAND test_price_calculator)

add_executable(test_expansion_market_writer tests/test_expansion_market_writer.cpp)
target_link_libraries(test_expansion_market_writer PRIVATE dzgen_core Qt::Test)
add_test(NAME test_expansion_market_writer COMMAND test_expansion_market_writer)

add_executable(test_trader_plan tests/test_trader_plan.cpp)
target_link_libraries(test_trader_plan PRIVATE dzgen_core Qt::Test)
add_test(NAME test_trader_plan COMMAND test_trader_plan)

add_executable(test_installed_mod tests/test_installed_mod.cpp)
target_link_libraries(test_installed_mod PRIVATE dzgen_core Qt::Test)
add_test(NAME test_installed_mod COMMAND test_installed_mod)

add_executable(test_launch_parameters tests/test_launch_parameters.cpp)
target_link_libraries(test_launch_parameters PRIVATE dzgen_core Qt::Test)
add_test(NAME test_launch_parameters COMMAND test_launch_parameters)

add_executable(test_launch_script tests/test_launch_script.cpp)
target_link_libraries(test_launch_script PRIVATE dzgen_core Qt::Test)
add_test(NAME test_launch_script COMMAND test_launch_script)

add_executable(test_trader_config tests/test_trader_config.cpp)
target_link_libraries(test_trader_config PRIVATE dzgen_core Qt::Test)
add_test(NAME test_trader_config COMMAND test_trader_config)

add_executable(test_trader_plus_config tests/test_trader_plus_config.cpp)
target_link_libraries(test_trader_plus_config PRIVATE dzgen_core Qt::Test)
add_test(NAME test_trader_plus_config COMMAND test_trader_plus_config)

add_executable(test_translations tests/test_translations.cpp)
target_link_libraries(test_translations PRIVATE Qt::Core Qt::Test)
target_compile_definitions(test_translations PRIVATE DZGEN_TRANSLATIONS_DIR="${CMAKE_SOURCE_DIR}/translations")
add_test(NAME test_translations COMMAND test_translations)

add_executable(test_service_installer tests/test_service_installer.cpp)
target_link_libraries(test_service_installer PRIVATE dzgen_core Qt::Test)
add_test(NAME test_service_installer COMMAND test_service_installer)