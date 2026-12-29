# AnvilManager.exe, the player's installer and management tool (design §15,
# issue #59). anvil_manager_core holds what it does without a window: finding
# the game, the install, repair and uninstall plans for the package it
# carries, plugin zips (checked with anvil check's own code, anvil_tool), the
# release check, the problem report and the start-up benchmark (its series,
# result, report, and the runner that starts the game) and the plugin
# catalog. The catalog's reader is anvil_catalog's, the release check
# anvil_net's, shared with anvil-overlay, and the zip reader anvil_zip's,
# shared with anvil_update. The tests link it directly.

add_library(anvil_manager_core STATIC
    src/benchmark_report.cpp
    src/benchmark_run.cpp
    src/benchmark_send.cpp
    src/benchmark_series.cpp
    src/benchmark_setup.cpp
    src/catalog.cpp
    src/crash_summaries.cpp
    src/elevated_step.cpp
    src/game.cpp
    src/install.cpp
    src/mods.cpp
    src/plugin_zip.cpp
    src/plugins_snapshot.cpp
    src/problem_report.cpp
    src/self_update.cpp
    src/start_menu.cpp
    src/team_list.cpp
    src/write_gate.cpp)
target_include_directories(anvil_manager_core PUBLIC src)
# wbemuuid, ole32, oleaut32: the antivirus names from Security Center (WMI).
# shell32, uuid: the Start menu shortcut.
target_link_libraries(anvil_manager_core PUBLIC anvil_catalog anvil_tool anvil_versions anvil_i18n anvil_net anvil_ui_model anvil_update anvil_zip PRIVATE advapi32 wbemuuid ole32 oleaut32 shell32 uuid)
if(MSVC)
    target_compile_options(anvil_manager_core PRIVATE /W4 /WX $<$<CONFIG:Release>:/O1> /Gy /Gw)
endif()

# The package AnvilManager.exe carries: `cmake --install --component anvil` of
# this build into a staging folder, zipped, linked in as resource ANVIL_PACKAGE.
# The Manager therefore always installs the Anvil of its own version.
set(ANVIL_MANAGER_STAGE ${CMAKE_CURRENT_BINARY_DIR}/package)
set(ANVIL_MANAGER_PACKAGE ${CMAKE_CURRENT_BINARY_DIR}/anvil-package.zip)
file(GLOB ANVIL_STANDARD_TRANSLATIONS CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/plugins/*/translations/*.toml)
add_custom_command(
    OUTPUT ${ANVIL_MANAGER_PACKAGE}
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${ANVIL_MANAGER_STAGE}
    COMMAND ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR} --config $<CONFIG> --component anvil
        --prefix ${ANVIL_MANAGER_STAGE}
    COMMAND ${CMAKE_COMMAND} -E chdir ${ANVIL_MANAGER_STAGE}
        ${CMAKE_COMMAND} -E tar cf ${ANVIL_MANAGER_PACKAGE} --format=zip -- version.dll anvil
    DEPENDS version_dll anvil_core_dll anvil_crash anvil_game anvil_overlay anvil_log_throttle anvil_map anvil_script anvil_inspector
        anvil_script_profiler anvil_model_reload anvil_update_plugin ${PROJECT_SOURCE_DIR}/dist/anvil.toml
        ${PROJECT_SOURCE_DIR}/dist/plugins-README.txt ${PROJECT_SOURCE_DIR}/LICENSE ${PROJECT_SOURCE_DIR}/README.md ${ANVIL_STANDARD_TRANSLATIONS}
    COMMENT "Anvil package for AnvilManager.exe"
    VERBATIM)
add_custom_target(anvil_manager_package DEPENDS ${ANVIL_MANAGER_PACKAGE})

# Only the SDK headers and the static loader are linked. The installed
# Evergreen runtime supplies the browser engine, outside the game folder.
FetchContent_Declare(webview2
    URL https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.3405.78/microsoft.web.webview2.1.0.3405.78.nupkg
    DOWNLOAD_NAME webview2.zip
    URL_HASH SHA256=d035807b2aaba871e8c014759626f566e96934e6ce6f0587056ee81d5228c373)
FetchContent_MakeAvailable(webview2)
set(WEBVIEW2_NATIVE "${webview2_SOURCE_DIR}/build/native")

# Bundle at build time. Changing the web sources never requires running
# a package manager or reconfiguring the rest of the project.
set(ANVIL_MANAGER_UI "${CMAKE_CURRENT_BINARY_DIR}/manager-ui.zip")
set(ANVIL_MANAGER_RC "${CMAKE_CURRENT_BINARY_DIR}/manager.rc")

# The plugin catalog of this build (ADR 0002), linked in as ANVIL_CATALOG.
set(ANVIL_MANAGER_CATALOG ${PROJECT_SOURCE_DIR}/catalog/plugins.json)
configure_file(app/manager.rc.in "${ANVIL_MANAGER_RC}.template" @ONLY)
add_custom_command(
    OUTPUT "${ANVIL_MANAGER_RC}" "${ANVIL_MANAGER_UI}"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/manager.html"
    COMMAND ${CMAKE_COMMAND} "-DOUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}" "-DSDK=${webview2_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/web/embed.cmake"
    DEPENDS web/embed.cmake web/index.html.in web/voyage.svg web/style.css web/icons.js web/app.js
        web/fonts/noto-sans.woff2 web/fonts/OFL.txt
        "${ANVIL_MANAGER_RC}.template" "${ANVIL_MANAGER_PACKAGE}" "${ANVIL_MANAGER_CATALOG}" "${webview2_SOURCE_DIR}/LICENSE.txt"
    COMMENT "Embedding the Manager's offline web interface"
    VERBATIM)
add_executable(anvil_manager WIN32
    app/appearance.cpp
    app/benchmark_tab.cpp
    app/elevation.cpp
    app/font_families.cpp
    app/main.cpp
    app/manager_app.cpp
    app/pin_card.cpp
    app/plugins_tab.cpp
    app/update_card.cpp
    app/updates_setting.cpp
    app/window_chrome.cpp
    app/web_view.cpp
    app/web_host.cpp
    app/web_plugins.cpp
    ${PROJECT_SOURCE_DIR}/src/ui/plugins_host.cpp
    app/platform.cpp
    app/AnvilManager.manifest
    ${CMAKE_CURRENT_BINARY_DIR}/manager.rc)
add_dependencies(anvil_manager anvil_manager_package)
target_include_directories(anvil_manager SYSTEM PRIVATE "${WEBVIEW2_NATIVE}/include")
target_link_libraries(anvil_manager PRIVATE anvil_manager_core "${WEBVIEW2_NATIVE}/x64/WebView2LoaderStatic.lib"
    dwrite winhttp shell32 ole32 shlwapi version dwmapi)
set_target_properties(anvil_manager PROPERTIES OUTPUT_NAME AnvilManager)
if(MSVC)
    target_compile_options(anvil_manager PRIVATE /W4 /WX $<$<CONFIG:Release>:/O1> /Gy /Gw)
    # The manifest in app/ says asInvoker; static imports come from System32
    # only, so the Manager never loads the game folder's version.dll.
    target_link_options(anvil_manager PRIVATE /MANIFESTUAC:NO /DEPENDENTLOADFLAG:0x800 $<$<CONFIG:Release>:/OPT:REF,ICF>)
endif()
