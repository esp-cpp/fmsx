# MSX (fMSX) as an emulator-SDK core: one file, msx.core, which runs on any
# firmware with the SDK (esp-cpp/emu-sdk, 1.2: it keeps its memory pool in
# the firmware's scratch block). The port's own glue (../port, written for the
# firmwares' BoxEmu) builds unchanged on emu-sdk's compat layer (COMPAT).
#
#   cmake -S sdk -B build-sdk -G Ninja -DEMU_SDK_DIR=<emu-sdk> \
#         -DCMAKE_TOOLCHAIN_FILE=<emu-sdk>/cmake/toolchain-<chip>.cmake
#   cmake --build build-sdk        # -> build-sdk/msx.core
cmake_minimum_required(VERSION 3.20)
project(msx-core C CXX ASM)

if(NOT EMU_SDK_DIR)
  message(FATAL_ERROR "-DEMU_SDK_DIR=<the emu-sdk checkout>")
endif()
include("${EMU_SDK_DIR}/cmake/emu_core.cmake")

set(P "${CMAKE_CURRENT_LIST_DIR}/..")
set(FM "${P}/fmsx")
file(GLOB emu_sources "${FM}/src/EMULib/*.c" "${FM}/src/fMSX/*.c" "${FM}/src/Z80/*.c")
file(GLOB glue_sources "${FM}/*.c")
# (as the firmwares build it: the emulator's sources see msxfix.h first)
set_source_files_properties(${emu_sources} PROPERTIES COMPILE_OPTIONS "-include;msxfix.h")
execute_process(COMMAND git describe --always --dirty --tags WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
                OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

emu_sdk_add_core(msx
  VERSION "${version}"
  COMPAT
  SOURCES ${emu_sources} ${glue_sources} "${P}/port/msx.cpp" "${CMAKE_CURRENT_LIST_DIR}/msx_core.cpp"
  INCLUDE_DIRS "${P}/port/include" "${FM}" "${FM}/src/EMULib" "${FM}/src/fMSX" "${FM}/src/Z80"
  DEFINITIONS "MSX_CORE_VERSION=\"${version}\"" BPS16 UNIX LSB_FIRST NARROW
  OPTIONS -O2 -include stdint.h -Wno-error=stringop-truncation -Wno-error=format-overflow -Wno-implicit-fallthrough
          -Wno-format-overflow -Wno-stringop-truncation -Wno-unused-but-set-variable -Wno-unused-variable
          $<$<COMPILE_LANGUAGE:CXX>:-Wno-register>)
