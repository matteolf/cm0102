# Convert generated target paths at execution time. Windows makensis needs
# backslashes for File directives; the cross-platform makensis keeps native /.
foreach(name EXE OUT_FILE SCRIPT)
    if(NOT DEFINED ${name})
        message(FATAL_ERROR "Missing NSIS input ${name}")
    endif()
    file(TO_NATIVE_PATH "${${name}}" NSIS_${name})
endforeach()
set(NSIS_VERSION_ARGS "")
foreach(name VERSION DISPLAY_VERSION)
    if(DEFINED ${name})
        list(APPEND NSIS_VERSION_ARGS "-D${name}=${${name}}")
    endif()
endforeach()
if(DEFINED SEASON_ZIP)
    file(TO_NATIVE_PATH "${SEASON_ZIP}" NSIS_SEASON_ZIP)
    list(APPEND NSIS_VERSION_ARGS "-DSEASON_ZIP=${NSIS_SEASON_ZIP}")
endif()
if(NOT DEFINED INTRO_LOGO_RGN OR NOT EXISTS "${INTRO_LOGO_RGN}")
    message(FATAL_ERROR "Missing Gold Edition intro logo INTRO_LOGO_RGN")
endif()
file(TO_NATIVE_PATH "${INTRO_LOGO_RGN}" NSIS_INTRO_LOGO_RGN)
list(APPEND NSIS_VERSION_ARGS "-DINTRO_LOGO_RGN=${NSIS_INTRO_LOGO_RGN}")
execute_process(COMMAND "${MAKENSIS}" -V3 -INPUTCHARSET UTF8
    ${NSIS_VERSION_ARGS}
    "-DEXE=${NSIS_EXE}"
    "-DOUT_FILE=${NSIS_OUT_FILE}" "${NSIS_SCRIPT}"
    RESULT_VARIABLE nsis_result)
if(NOT nsis_result EQUAL 0)
    message(FATAL_ERROR "Roster installer failed: ${nsis_result}")
endif()
