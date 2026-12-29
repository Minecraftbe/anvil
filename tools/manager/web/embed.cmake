file(READ "${CMAKE_CURRENT_LIST_DIR}/style.css" MANAGER_STYLE)
file(READ "${CMAKE_CURRENT_LIST_DIR}/voyage.svg" MANAGER_VOYAGE)
file(READ "${CMAKE_CURRENT_LIST_DIR}/icons.js" MANAGER_ICONS)
file(READ "${CMAKE_CURRENT_LIST_DIR}/app.js" MANAGER_APP)
file(READ "${SDK}/LICENSE.txt" SDK_LICENSE)
string(REPLACE "&" "&amp;" SDK_LICENSE "${SDK_LICENSE}")
string(REPLACE "<" "&lt;" SDK_LICENSE "${SDK_LICENSE}")
configure_file("${CMAKE_CURRENT_LIST_DIR}/index.html.in" "${OUTPUT_DIR}/manager.html" @ONLY)
file(SIZE "${OUTPUT_DIR}/manager.html" BYTES)
if(BYTES GREATER 2000000)
    message(FATAL_ERROR "The embedded UI exceeds WebView2's NavigateToString limit")
endif()
# One entry, unpacked directly to memory by the Manager's existing ZIP reader.
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf manager-ui.zip --format=zip -- manager.html
    WORKING_DIRECTORY "${OUTPUT_DIR}" COMMAND_ERROR_IS_FATAL ANY)

# Visual Studio's resource compiler needs a new input timestamp when an
# RCDATA asset changes, even if the name in the template hasn't changed.
file(READ "${OUTPUT_DIR}/manager.rc.template" RC)
file(WRITE "${OUTPUT_DIR}/manager.rc" "${RC}")
