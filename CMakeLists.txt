cmake_minimum_required(VERSION 3.22)

project(SensePanel
    VERSION 1.1.1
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
set(SENSEPANEL_HAS_UDEV OFF)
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
    src/platform/linux/IInputProvider.h
    src/platform/linux/SdlInputProvider.h
    src/platform/linux/SdlInputProvider.cpp
    src/platform/linux/FakeInputProvider.h
    src/platform/linux/FakeInputProvider.cpp
    src/platform/linux/IBlueZClient.h
    src/platform/linux/BlueZClient.h
    src/platform/linux/BlueZClient.cpp
    src/platform/linux/FakeBlueZClient.h
    src/platform/linux/FakeBlueZClient.cpp
    src/platform/linux/UdevMonitor.h
    src/platform/linux/UdevMonitor.cpp
    src/platform/linux/AutostartManager.h
    src/platform/linux/AutostartManager.cpp
    src/platform/linux/TrayController.h
    src/platform/linux/TrayController.cpp
    src/platform/linux/SystemThemeDetector.h
    src/platform/linux/SystemThemeDetector.cpp
    src/app/AppSettings.h
    src/app/AppSettings.cpp
    src/app/AppController.h
    src/app/AppController.cpp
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
    src/profiles/ProfileRepository.h
    src/profiles/ProfileRepository.cpp
    src/profiles/ProfileApplier.h
    src/profiles/ProfileApplier.cpp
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

# Compile Qt translations (.ts -> .qm) embedded via Qt resource
qt_add_lrelease(sensepanel_core
    TS_FILES
        i18n/sensepanel_pt_BR.ts
        i18n/sensepanel_en_US.ts
    QM_FILES_OUTPUT_VARIABLE SENSEPANEL_QM_FILES
)

qt_add_resources(sensepanel_core "sensepanel_i18n"
    PREFIX "/i18n"
    BASE "${CMAKE_CURRENT_BINARY_DIR}"
    FILES ${SENSEPANEL_QM_FILES}
)

set_source_files_properties(qml/theme/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

set(SENSEPANEL_QML_FILES
    qml/App.qml
    qml/theme/Theme.qml
    qml/components/SenseIcon.qml
    qml/components/SenseButton.qml
    qml/components/SenseComboBox.qml
    qml/components/SenseSwitch.qml
    qml/components/StatusChip.qml
    qml/components/InlineNotice.qml
    qml/components/BatteryAlertControl.qml
    qml/components/BatteryIndicator.qml
    qml/components/SettingsRow.qml
    qml/components/SliderSpinRow.qml
    qml/components/LiveEdit.qml
    qml/components/ControllerPreview.qml
    qml/components/TriggerChart.qml
    qml/components/ConfirmationDialog.qml
    qml/components/EmptyDeviceState.qml
    qml/pages/OverviewPage.qml
    qml/pages/LightingPage.qml
    qml/pages/TriggersPage.qml
    qml/pages/AudioPage.qml
    qml/pages/HapticsPage.qml
    qml/pages/InputTesterPage.qml
    qml/pages/ProfilesPage.qml
    qml/pages/DiagnosticsPage.qml
    qml/pages/PreferencesPage.qml
)

set(SENSEPANEL_RESOURCES
    qml/theme/qmldir
    assets/icons/sensepanel.svg
    assets/illustrations/controller-schematic.svg
    assets/illustrations/controllers/black.svg
    assets/illustrations/controllers/white.svg
    assets/illustrations/controllers/chroma-green.svg
    assets/illustrations/controllers/galactic.svg
    assets/illustrations/controllers/retro.svg
    assets/illustrations/controllers/chroma-blue.svg
    assets/illustrations/controllers/starlight.svg
    assets/illustrations/controllers/purple.svg
    assets/illustrations/controllers/edge.svg
    assets/illustrations/controllers/camo.svg
    assets/illustrations/controllers/stick.svg
    assets/illustrations/controllers/cosmic-red.svg
    assets/illustrations/controllers/nova-pink.svg
    assets/illustrations/controllers/ice-blue.svg
    assets/illustrations/controllers/volcanic-red.svg
    assets/illustrations/controllers/cobalt-blue.svg
    assets/illustrations/controllers/sterling-silver.svg
    assets/illustrations/controllers/chroma-pearl.svg
    assets/illustrations/controllers/techno-red.svg
    assets/illustrations/controllers/remix-green.svg
    assets/illustrations/controllers/rhythm-blue.svg
    assets/illustrations/controllers/edge-black.svg
    assets/illustrations/controllers/edge-retro.svg
    assets/illustrations/controllers/gow-ragnarok.svg
    assets/illustrations/controllers/hogwarts.svg
    assets/illustrations/controllers/lebron.svg
    assets/illustrations/controllers/ffxvi.svg
    assets/illustrations/controllers/spider-man-2.svg
    assets/illustrations/controllers/concord.svg
    assets/illustrations/controllers/astro-bot.svg
    assets/illustrations/controllers/astro-bot-joyful.svg
    assets/illustrations/controllers/fortnite.svg
    assets/illustrations/controllers/helldivers-2.svg
    assets/illustrations/controllers/monster-hunter-wilds.svg
    assets/illustrations/controllers/last-of-us.svg
    assets/illustrations/controllers/death-stranding-2.svg
    assets/illustrations/controllers/ghost-yotei-gold.svg
    assets/illustrations/controllers/ghost-yotei-black.svg
    assets/illustrations/controllers/gow-20.svg
    assets/illustrations/controllers/icon-blue.svg
    assets/illustrations/controllers/genshin.svg
    assets/illustrations/controllers/marathon.svg
    assets/illustrations/controllers/007-first-light.svg
    assets/illustrations/controllers/wolverine-yellow.svg
    assets/illustrations/controllers/wolverine-adamantium.svg
    assets/illustrations/controllers/gta-vi-white.svg
    assets/illustrations/controllers/lisa.svg
    assets/illustrations/controllers/gran-turismo.svg
    assets/illustrations/controllers/prism-orange.svg
    assets/illustrations/controllers/prism-green.svg
    assets/illustrations/controllers/prism-gray.svg
    assets/illustrations/controllers/stick-red.svg
    assets/illustrations/controllers/stick-lime.svg
    assets/illustrations/controllers/stick-cyan.svg
    assets/illustrations/controllers/stick-silver.svg
    assets/illustrations/controllers/stick-blue.svg
    assets/illustrations/controllers/stick-teal.svg
    assets/illustrations/controllers/stick-yellow.svg
)

qt_add_library(sensepanel_qml STATIC)

qt_add_qml_module(sensepanel_qml
    URI SensePanel
    VERSION 1.0
    RESOURCE_PREFIX "/"
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/SensePanel"
    QML_FILES ${SENSEPANEL_QML_FILES}
    RESOURCES ${SENSEPANEL_RESOURCES}
)

target_link_libraries(sensepanel_qml PUBLIC sensepanel_core)

qt_add_executable(sensepanel
    src/main.cpp
)

target_link_libraries(sensepanel PRIVATE sensepanel_core sensepanel_qml sensepanel_qmlplugin)

# Install rules (staged local prefix or CPack packaging)
include(GNUInstallDirs)

install(TARGETS sensepanel
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES packaging/io.github.sensepanel.SensePanel.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(FILES assets/icons/sensepanel.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    RENAME io.github.sensepanel.SensePanel.svg
)
install(FILES LICENSE assets/THIRD_PARTY_NOTICES.md README.md
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
)

# CPack configuration (DEB + TGZ for Linux x86_64)
set(CPACK_PACKAGE_NAME "sensepanel")
set(CPACK_PACKAGE_VENDOR "SensePanel Contributors")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Linux desktop manager for DualSense and DualSense Edge controllers")
set(CPACK_PACKAGE_CONTACT "SensePanel Maintainers <maintainers@sensepanel.local>")
set(CPACK_GENERATOR "DEB;TGZ")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-svg-plugins | libqt6svg6 (<< 6.8), qml6-module-qtqml, qml6-module-qtqml-models, qml6-module-qtqml-workerscript, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qtquick-dialogs, qml6-module-qtquick-shapes")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-wayland")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_SOURCE_DIR}/dist")
include(CPack)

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
            SENSEPANEL_APP_BIN_PATH="$<TARGET_FILE:sensepanel>"
        )
        add_dependencies(${target_name} fake_dualsensectl sensepanel)
        add_test(NAME ${target_name} COMMAND ${target_name})
        set_tests_properties(${target_name} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_DISABLE_DISK_CACHE=1"
        )
    endfunction()

    sensepanel_add_test(test_command_builder tests/unit/test_command_builder.cpp)
    sensepanel_add_test(test_cli_parser tests/unit/test_cli_parser.cpp)
    sensepanel_add_test(test_process_runner tests/integration/test_process_runner.cpp)
    sensepanel_add_test(test_client_queue tests/integration/test_client_queue.cpp)
    sensepanel_add_test(test_profiles tests/unit/test_profiles.cpp)
    sensepanel_add_test(test_platform_services tests/unit/test_platform_services.cpp)
    sensepanel_add_test(test_security_and_smoke tests/integration/test_security_and_smoke.cpp)

    # T08: Qt Quick Test suite (loads real QML module + AppController)
    qt_add_executable(test_qml_ui tests/qml/test_qml_ui.cpp)
    target_link_libraries(test_qml_ui PRIVATE sensepanel_core sensepanel_qml sensepanel_qmlplugin Qt6::Test Qt6::QuickTest)
    target_compile_definitions(test_qml_ui PRIVATE
        QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/qml"
    )
    add_test(NAME test_qml_ui COMMAND test_qml_ui -input "${CMAKE_CURRENT_SOURCE_DIR}/tests/qml")
    set_tests_properties(test_qml_ui PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_DISABLE_DISK_CACHE=1"
    )
endif()
