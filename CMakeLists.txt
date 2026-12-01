cmake_minimum_required(VERSION 3.22)

project(SensePanel
    VERSION 1.0.0
    DESCRIPTION "Linux desktop utility for DualSense and DualSense Edge controllers"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

option(SENSEPANEL_BUILD_TESTS "Build automated unit, integration, and QML tests" ON)
option(SENSEPANEL_ENABLE_SANITIZERS "Enable ASan and UBSan in debug builds" OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    Widgets
    DBus
    Svg
    LinguistTools
)

find_package(PkgConfig QUIET)
set(SENSEPANEL_HAS_SDL2 OFF)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2 QUIET IMPORTED_TARGET sdl2)
    if(SDL2_FOUND)
        set(SENSEPANEL_HAS_SDL2 ON)
    endif()
    pkg_check_modules(LIBUDEV QUIET IMPORTED_TARGET libudev)
    if(LIBUDEV_FOUND)
        set(SENSEPANEL_HAS_UDEV ON)
    endif()
endif()

message(STATUS "SensePanel: Qt ${Qt6_VERSION}, SDL2=${SENSEPANEL_HAS_SDL2}, libudev=${SENSEPANEL_HAS_UDEV}")

if(SENSEPANEL_ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(sensepanel_core STATIC
    src/domain/Types.h
    src/domain/Types.cpp
    src/domain/Validators.h
    src/domain/Validators.cpp
    src/platform/linux/XdgPaths.h
    src/platform/linux/XdgPaths.cpp
    src/app/AppSettings.h
    src/app/AppSettings.cpp
    src/services/CommandBuilder.h
    src/services/CommandBuilder.cpp
    src/services/CliParser.h
    src/services/CliParser.cpp
    src/services/ExecutableResolver.h
    src/services/ExecutableResolver.cpp
    src/services/IProcessRunner.h
    src/services/QProcessRunner.h
    src/services/QProcessRunner.cpp
    src/services/FakeProcessRunner.h
    src/services/FakeProcessRunner.cpp
    src/services/DualSenseClient.h
    src/services/DualSenseClient.cpp
    src/models/DeviceListModel.h
    src/models/DeviceListModel.cpp
)

target_include_directories(sensepanel_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(sensepanel_core PUBLIC
    SENSEPANEL_VERSION="${PROJECT_VERSION}"
    SENSEPANEL_APP_ID="io.github.sensepanel.SensePanel"
    $<$<BOOL:${SENSEPANEL_HAS_SDL2}>:SENSEPANEL_HAS_SDL2=1>
    $<$<BOOL:${SENSEPANEL_HAS_UDEV}>:SENSEPANEL_HAS_UDEV=1>
)

target_compile_options(sensepanel_core PRIVATE
    -Wall -Wextra -Wpedantic
)

target_link_libraries(sensepanel_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Widgets
    Qt6::DBus
    Qt6::Svg
)

if(SENSEPANEL_HAS_SDL2)
    target_link_libraries(sensepanel_core PUBLIC PkgConfig::SDL2)
endif()
if(SENSEPANEL_HAS_UDEV)
    target_link_libraries(sensepanel_core PUBLIC PkgConfig::LIBUDEV)
endif()

qt_add_executable(sensepanel
    src/main.cpp
)

target_link_libraries(sensepanel PRIVATE sensepanel_core)

qt_add_qml_module(sensepanel
    URI SensePanel
    VERSION 1.0
    QML_FILES
        qml/App.qml
    RESOURCES
        assets/icons/sensepanel.svg
        assets/illustrations/controller-schematic.svg
)

if(SENSEPANEL_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test QuickTest)

    add_executable(fake_dualsensectl
        tests/fixtures/fake_dualsensectl.cpp
    )
    target_compile_options(fake_dualsensectl PRIVATE -Wall -Wextra)

    function(sensepanel_add_test target_name source_file)
        add_executable(${target_name} ${source_file})
        target_link_libraries(${target_name} PRIVATE sensepanel_core Qt6::Test)
        target_compile_definitions(${target_name} PRIVATE
            SENSEPANEL_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
            SENSEPANEL_FAKE_CLI_PATH="$<TARGET_FILE:fake_dualsensectl>"
        )
        add_dependencies(${target_name} fake_dualsensectl)
        add_test(NAME ${target_name} COMMAND ${target_name})
        set_tests_properties(${target_name} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_DISABLE_DISK_CACHE=1"
        )
    endfunction()

    sensepanel_add_test(test_command_builder tests/unit/test_command_builder.cpp)
    sensepanel_add_test(test_cli_parser tests/unit/test_cli_parser.cpp)
    sensepanel_add_test(test_process_runner tests/integration/test_process_runner.cpp)
    sensepanel_add_test(test_client_queue tests/integration/test_client_queue.cpp)
endif()
