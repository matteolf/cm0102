# Convert generated target paths at execution time. Windows makensis needs
# backslashes for File directives; the cross-platform makensis keeps native /.
foreach(name EXE INTAKE_PACK OUT_FILE SCRIPT)
    if(NOT DEFINED ${name})
        message(FATAL_ERROR "Missing NSIS input ${name}")
    endif()
    file(TO_NATIVE_PATH "${${name}}" NSIS_${name})
endforeach()
execute_process(COMMAND "${MAKENSIS}" -V3 -INPUTCHARSET UTF8
    "-DEXE=${NSIS_EXE}" "-DINTAKE_PACK=${NSIS_INTAKE_PACK}"
    "-DOUT_FILE=${NSIS_OUT_FILE}" "${NSIS_SCRIPT}"
    RESULT_VARIABLE nsis_result)
if(NOT nsis_result EQUAL 0)
    message(FATAL_ERROR "Roster installer failed: ${nsis_result}")
endif()
