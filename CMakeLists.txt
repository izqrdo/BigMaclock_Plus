cmake_minimum_required(VERSION 3.13)
# Option 1: Environment variable (user sets RETRO68_ROOT before running cmake)
# Or pass via command line: -DRETRO68_ROOT=/path/to/retro68
if(NOT DEFINED RETRO68_ROOT)
  set(RETRO68_ROOT $ENV{RETRO68_ROOT} CACHE PATH "Path to Retro68 toolchain")
endif()
# Set toolchain file relative to RETRO68_ROOT
if(NOT CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "${RETRO68_ROOT}/m68k-apple-macos/cmake/retro68.toolchain.cmake")
endif()
project(BigMaclock C)
set(CMAKE_C_STANDARD 11)

foreach(prefix RANGE 0 9)
  foreach(kind zip label)
    set(file "${kind}${prefix}.bin")
    configure_file("zipdata/${file}" "${file}" COPYONLY)
    list(APPEND zip_files "${CMAKE_CURRENT_BINARY_DIR}/${file}")
    file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/zipdata/${file}" digest)
    string(APPEND ZIP_HASHES "${digest} ")
  endforeach()
endforeach()
configure_file(zipdata/zipcodes.r.in zipcodes.r @ONLY)

add_executable(BigMaclock bigclock.c weather.c weather_mac.c zipcodes.c)
set_target_properties(BigMaclock PROPERTIES OUTPUT_NAME BigMaclock.code.bin)
target_link_options(BigMaclock PRIVATE "LINKER:--gc-sections")
target_link_libraries(BigMaclock PRIVATE
  "-Wl,--start-group" OpenTransportApp OpenTptInet OpenTransport "-Wl,--end-group")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(resource_files "${CMAKE_CURRENT_SOURCE_DIR}/resources.r"
                   "${CMAKE_CURRENT_SOURCE_DIR}/finder-icon.r"
                   "${CMAKE_CURRENT_BINARY_DIR}/zipcodes.r")
add_custom_command(OUTPUT BigMaclock.bin BigMaclock.dsk
  COMMAND "${REZ}" "${REZ_TEMPLATES_PATH}/Retro68APPL.r"
          -I "${REZ_INCLUDE_PATH}" --copy "$<TARGET_FILE:BigMaclock>"
          -o BigMaclock.bin -t APPL -c BClk ${resource_files}
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/package_app.py"
          BigMaclock.bin BigMaclock.dsk
  DEPENDS BigMaclock ${resource_files} ${zip_files} tools/package_app.py
  VERBATIM)
add_custom_target(BigMaclock_APPL ALL DEPENDS BigMaclock.bin BigMaclock.dsk)

