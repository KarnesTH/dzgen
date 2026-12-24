cmake_minimum_required(VERSION 4.3)
project(dzgen VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg LinguistTools)

add_executable(dzgen src/main.cpp)
target_compile_definitions(dzgen PRIVATE DZGEN_VERSION="${PROJECT_VERSION}")
target_link_libraries(dzgen PRIVATE dzgen_core Qt::Gui Qt::Widgets Qt::Svg)
install(TARGETS dzgen)

add_subdirectory(src/core)
add_subdirectory(src/cli)
add_subdirectory(src/gui)

file(GLOB DZGEN_ICONS CONFIGURE_DEPENDS RELATIVE ${PROJECT_SOURCE_DIR} assets/icons/*.svg)
qt_add_resources(dzgen "dzgen_assets" PREFIX "/" BASE assets FILES assets/dzgen_logo.svg ${DZGEN_ICONS})
qt_add_resources(dzgen "dzgen_styles" PREFIX "/" BASE resources FILES
        resources/styles/kd-ui.qss
        resources/styles/dzgen.qss
        resources/styles/check.svg
        resources/styles/minus.svg
)
qt_add_translations(TARGETS dzgen SOURCE_TARGETS dzgen dzgen_core TS_FILES
        translations/dzgen_de.ts
        translations/dzgen_en.ts
)

include(CTest)
if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()