# Writes version.h with a stable release number and optional `git describe` (the last tag, the commits since it, the commit, and -dirty for
# changes not committed), for the client report. Run on each build; the file is written only when the
# text changes, so an unchanged version rebuilds nothing.
execute_process(
    COMMAND git describe --tags --always --dirty
    WORKING_DIRECTORY "${SRC}"
    OUTPUT_VARIABLE ver
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
if(ver)
    set(ver "${RELEASE} (${ver})")
else()
    set(ver "${RELEASE}")
endif()
set(text "#pragma once\n#define COMFYATMOS_VERSION \"${ver}\"\n")
if(EXISTS "${OUT}")
    file(READ "${OUT}" old)
endif()
if(NOT "${old}" STREQUAL "${text}")
    file(WRITE "${OUT}" "${text}")
endif()
