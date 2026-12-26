# CMake build for Windows (MSVC). Builds edgetpu.dll against the LiteRT 2.5.0 headers in third_party/litert.
cmake_minimum_required(VERSION 3.24)
project(libedgetpu LANGUAGES C CXX)
if(NOT MSVC)
  message(FATAL_ERROR "This CMakeLists.txt supports Windows / MSVC only")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(THROTTLE_EDGE_TPU "Standard clock (OFF: maximum clock, the device gets hotter)" ON)

include(FetchContent)
set(ABSL_MSVC_STATIC_RUNTIME ON CACHE BOOL "" FORCE)
set(ABSL_PROPAGATE_CXX_STD ON CACHE BOOL "" FORCE)
set(FLATBUFFERS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FLATBUFFERS_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(absl GIT_REPOSITORY https://github.com/abseil/abseil-cpp.git GIT_TAG 20260817.0 GIT_SHALLOW ON)
FetchContent_Declare(flatbuffers GIT_REPOSITORY https://github.com/google/flatbuffers.git GIT_TAG v26.12.11 GIT_SHALLOW ON)
# Use the official libusb Windows binary, linked dynamically as a DLL (LGPL-2.1)
# CMake cannot extract this 7z archive, so use the tar.exe that comes with Windows
set(LIBUSB_ROOT ${CMAKE_BINARY_DIR}/libusb-1.0.30)
file(DOWNLOAD https://github.com/libusb/libusb/releases/download/v1.0.30/libusb-1.0.30.7z ${LIBUSB_ROOT}.7z
  EXPECTED_HASH SHA256=7fb1dfec805b97983763d7d0ae244320da12add1003d4249c96cc4d586398c79)
if(NOT EXISTS ${LIBUSB_ROOT}/VS2022/MS64/dll/libusb-1.0.lib)
  file(MAKE_DIRECTORY ${LIBUSB_ROOT})
  execute_process(COMMAND $ENV{SystemRoot}/System32/tar.exe -xf ${LIBUSB_ROOT}.7z -C ${LIBUSB_ROOT} COMMAND_ERROR_IS_FATAL ANY)
endif()
# Remove local folder names from the source paths that appear in logs (dependencies included)
file(TO_NATIVE_PATH "${CMAKE_SOURCE_DIR}/" SRC_NATIVE)
file(TO_NATIVE_PATH "${CMAKE_BINARY_DIR}/_deps/" DEPS_NATIVE)
add_compile_options("/d1trimfile:${DEPS_NATIVE}" "/d1trimfile:${SRC_NATIVE}")
FetchContent_MakeAvailable(absl flatbuffers)
file(COPY ${LIBUSB_ROOT}/include/libusb.h DESTINATION ${CMAKE_BINARY_DIR}/gen/libusb-1.0)
file(COPY ${LIBUSB_ROOT}/include/libusb.h DESTINATION ${CMAKE_BINARY_DIR}/gen/libusb)

set(GEN ${CMAKE_BINARY_DIR}/gen)
set(GEN_HDRS)
foreach(f executable/executable api/driver_options)
  get_filename_component(dir ${f} DIRECTORY)
  add_custom_command(OUTPUT ${GEN}/${f}_generated.h
    COMMAND flatc --cpp --gen-object-api --force-empty --gen-mutable -o ${GEN}/${dir} ${CMAKE_SOURCE_DIR}/${f}.fbs
    DEPENDS flatc ${f}.fbs VERBATIM)
  list(APPEND GEN_HDRS ${GEN}/${f}_generated.h)
endforeach()

# Turn the firmware (.bin files from the upstream repository) into a header
set(fw "namespace {\n")
foreach(n apex_latest_single_ep apex_latest_multi_ep)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS driver/usb/${n}.bin)
  file(READ driver/usb/${n}.bin hex HEX)
  string(REGEX REPLACE "(..)" "0x\\1," hex "${hex}")
  string(REGEX REPLACE "(................................................................................)" "\\1\n" hex "${hex}")
  string(APPEND fw "const unsigned char ${n}[] = {\n${hex}};\nconstexpr unsigned int ${n}_len = sizeof(${n});\n")
endforeach()
file(CONFIGURE OUTPUT ${GEN}/driver/usb/usb_latest_firmware.h CONTENT "${fw}}  // namespace\n" @ONLY)

file(GLOB SRCS CONFIGURE_DEPENDS api/*.cc driver/*.cc driver/beagle/*.cc driver/interrupt/*.cc driver/kernel/*.cc
  driver/kernel/windows/*.cc driver/memory/*.cc driver/mmio/*.cc driver/registers/*.cc driver/usb/*.cc
  driver_shared/time_stamper/*.cc port/*.cc port/default/*.cc port/default/port_from_tf/*.cc tflite/*.cc)
list(FILTER SRCS EXCLUDE REGEX "_(linux|darwin|default|portable)\\.cc$|_test\\.cc$|driver/driver_helper\\.cc$|/fake_|socket_registers\\.cc$|posix_time\\.cc$")

add_library(edgetpu SHARED ${SRCS} ${GEN_HDRS} third_party/litert/tflite/core/c/common.cc tflite/public/edgetpu.rc)
target_include_directories(edgetpu PRIVATE ${CMAKE_SOURCE_DIR} third_party/litert ${GEN})
target_compile_definitions(edgetpu PRIVATE DARWINN_PORT_DEFAULT EDGETPU_COMPILE_LIBRARY WIN32_LEAN_AND_MEAN NOMINMAX NOGDI
  _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS _SILENCE_ALL_CXX17_DEPRECATION_WARNINGS
  $<$<BOOL:${THROTTLE_EDGE_TPU}>:THROTTLE_EDGE_TPU>)
target_compile_options(edgetpu PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/utf-8 /bigobj /W3 /wd4244 /wd4267 /wd4018>)
target_link_libraries(edgetpu PRIVATE absl::flags absl::flags_parse absl::flat_hash_map absl::status absl::statusor
  absl::strings absl::str_format absl::synchronization absl::time absl::optional absl::span flatbuffers
  ${LIBUSB_ROOT}/VS2022/MS64/dll/libusb-1.0.lib)
# Shown by edgetpu_version(), to tell this build from the one distributed by Google
set_source_files_properties(port/default/builddata.cc PROPERTIES COMPILE_DEFINITIONS
  "BUILD_EMBED_LABEL=\"unofficial build for LiteRT 2.5.0\"")
add_custom_command(TARGET edgetpu POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
  ${LIBUSB_ROOT}/VS2022/MS64/dll/libusb-1.0.dll $<TARGET_FILE_DIR:edgetpu>)
