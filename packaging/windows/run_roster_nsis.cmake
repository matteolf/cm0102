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
execute_process(COMMAND "${MAKENSIS}" -V3 -INPUTCHARSET UTF8
    ${NSIS_VERSION_ARGS}
    "-DEXE=${NSIS_EXE}"
    "-DOUT_FILE=${NSIS_OUT_FILE}" "${NSIS_SCRIPT}"
    RESULT_VARIABLE nsis_result)
if(NOT nsis_result EQUAL 0)
    message(FATAL_ERROR "Roster installer failed: ${nsis_result}")
endif()
