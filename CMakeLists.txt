cmake_minimum_required(VERSION 3.20)

project(emberpp
    VERSION 0.2.0
    DESCRIPTION "Ember++ Wayland emoji picker"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Quick Qml Network ShaderTools)
find_package(LayerShellQt 6.6 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(Wayland REQUIRED IMPORTED_TARGET wayland-client)
qt_standard_project_setup(REQUIRES 6.8)

option(EMBERPP_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(SOURCES
    src/main.cpp
    src/emoji_model.cpp
    src/history.cpp
    src/insertion.cpp
    src/instance.cpp
    src/picker.cpp
    src/theme.cpp
)
set(HEADERS
    src/emoji_model.h
    src/history.h
    src/insertion.h
    src/instance.h
    src/picker.h
    src/theme.h
)

qt_add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})
target_include_directories(${PROJECT_NAME} PRIVATE src)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    PICKER_APP_NAME="${PROJECT_NAME}"
    PICKER_DATA_NAME="emoji-picker"
)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core Qt6::Gui Qt6::Quick Qt6::Qml Qt6::Network
    LayerShellQt::Interface PkgConfig::Wayland
)

if(EMBERPP_SANITIZE)
    target_compile_options(${PROJECT_NAME} PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address,undefined)
endif()

set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(qml/LiquidGlass.qml PROPERTIES QT_RESOURCE_ALIAS LiquidGlass.qml)
qt_add_qml_module(${PROJECT_NAME}
    URI EmojiPicker
    QML_FILES qml/Main.qml qml/LiquidGlass.qml
)
qt_add_shaders(${PROJECT_NAME} liquid_glass PREFIX "/" FILES shaders/liquid-glass.frag)
qt_add_resources(${PROJECT_NAME} emoji_data
    PREFIX "/"
    FILES data/emoji.json
)
qt_add_resources(${PROJECT_NAME} app_icon
    PREFIX "/"
    FILES data/ember-plus-plus.png
)

include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/ember-plus-plus.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/ember-plus-plus.png
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(picker_tests
        tests/picker_tests.cpp src/emoji_model.cpp src/history.cpp src/theme.cpp src/theme.h
    )
    target_include_directories(picker_tests PRIVATE src)
    target_compile_options(picker_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(picker_tests PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
    if(EMBERPP_SANITIZE)
        target_compile_options(picker_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(picker_tests PRIVATE -fsanitize=address,undefined)
    endif()
    qt_add_resources(picker_tests emoji_test_data PREFIX "/" FILES data/emoji.json)
    add_test(NAME picker_tests COMMAND picker_tests)
endif()

install(FILES data/Emojibase-LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${PROJECT_NAME})
install(FILES README.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/${PROJECT_NAME})
install(FILES data/README.md data/Emojibase-LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/${PROJECT_NAME}/data)
install(DIRECTORY examples/ DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/${PROJECT_NAME}/examples)
