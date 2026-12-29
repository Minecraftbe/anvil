file(READ "${CMAKE_CURRENT_LIST_DIR}/style.css" MANAGER_STYLE)
file(READ "${CMAKE_CURRENT_LIST_DIR}/voyage.svg" MANAGER_VOYAGE)
file(READ "${CMAKE_CURRENT_LIST_DIR}/icons.js" MANAGER_ICONS)
file(READ "${CMAKE_CURRENT_LIST_DIR}/app.js" MANAGER_APP)
# Encode the binary face in a data URL at build time. WebView2 loads it
# from the same compressed document as the CSS, without a file origin.
file(READ "${CMAKE_CURRENT_LIST_DIR}/fonts/noto-sans.woff2" NOTO_WOFF2 HEX)
string(REGEX REPLACE "(..)" "%\\1" NOTO_WOFF2 "${NOTO_WOFF2}")
function(read_license path name)
    file(READ "${path}" text)
    string(REPLACE "&" "&amp;" text "${text}")
    string(REPLACE "<" "&lt;" text "${text}")
    set(${name} "${text}" PARENT_SCOPE)
endfunction()
read_license("${SDK}/LICENSE.txt" SDK_LICENSE)
read_license("${CMAKE_CURRENT_LIST_DIR}/fonts/OFL.txt" FONT_LICENSE)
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
