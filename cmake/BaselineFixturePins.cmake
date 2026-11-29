# Strict operation-fixture qualification pins, run only by fixture build commands (BaselineOperationFixtures and the
# baseline_operation_fixtures_build ctest setup), never by production configure. Each PIN_FILE_<i> must hash to
# PIN_SHA256_<i>, its reviewed literal; nothing is learned from the file.
if(NOT DEFINED PIN_LABEL OR NOT PIN_COUNT MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "BaselineFixturePins.cmake requires PIN_LABEL and a positive PIN_COUNT")
endif()
math(EXPR _pin_last "${PIN_COUNT} - 1")
foreach(_pin_index RANGE ${_pin_last})
    set(_pin_file "${PIN_FILE_${_pin_index}}")
    set(_pin_expected "${PIN_SHA256_${_pin_index}}")
    string(LENGTH "${_pin_expected}" _pin_length)
    if(NOT _pin_length EQUAL 64 OR NOT _pin_expected MATCHES "^[0-9a-f]+$" OR NOT EXISTS "${_pin_file}"
            OR IS_DIRECTORY "${_pin_file}")
        message(FATAL_ERROR "${PIN_LABEL}: pin ${_pin_index} ('${_pin_file}', '${_pin_expected}') is not a file with a "
            "lowercase SHA256")
    endif()
    file(SHA256 "${_pin_file}" _pin_actual)
    if(NOT _pin_actual STREQUAL _pin_expected)
        message(FATAL_ERROR "${PIN_LABEL}: ${_pin_file} is ${_pin_actual}, not the reviewed ${_pin_expected}; the fixture "
            "needs Root's explicit requalification")
    endif()
endforeach()
