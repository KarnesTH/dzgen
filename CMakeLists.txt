cmake_minimum_required(VERSION 4.3)
project(dzgen
        VERSION 0.1.0
        DESCRIPTION "Generator for DayZ server files"
        HOMEPAGE_URL "https://github.com/KarnesTH/dzgen"
        LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg LinguistTools)

add_executable(dzgen src/main.cpp)
target_compile_definitions(dzgen PRIVATE DZGEN_VERSION="${PROJECT_VERSION}")
target_link_libraries(dzgen PRIVATE dzgen_core Qt::Gui Qt::Widgets Qt::Svg)
install(TARGETS dzgen)
if (UNIX AND NOT APPLE)
    install(FILES resources/dzgen.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES assets/dzgen-logo.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps RENAME dzgen.svg)
    install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DOCDIR} RENAME copyright)
endif ()

add_subdirectory(src/core)
add_subdirectory(src/cli)
add_subdirectory(src/gui)

file(GLOB DZGEN_ICONS CONFIGURE_DEPENDS RELATIVE ${PROJECT_SOURCE_DIR} assets/icons/*.svg)
qt_add_resources(dzgen "dzgen_assets" PREFIX "/" BASE assets FILES assets/dzgen-logo.svg ${DZGEN_ICONS})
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

set(CPACK_GENERATOR DEB)
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_STRIP_FILES ON)
set(CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
        OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Karnes Development <info@karnes-development.de>")
set(CPACK_DEBIAN_PACKAGE_SECTION utils)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS qt6-svg-plugins)
include(CPack)