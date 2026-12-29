# ------------------------------------------------------------------------------
# CMake for lcomplex
# ------------------------------------------------------------------------------
# Setup with Visual Studio 17 2022 generator for x64
# ------------------------------------------------------------------------------
# Visual Studio is a mutlti-configuration generator
# https://stackoverflow.com/questions/24460486/
#
# Basic instructions for out-of-source build
# ------------------------------------------
# mkdir build && cd build
# cmake .. -G "Visual Studio 17 2022" -A x64
# cmake --build . --config Release
# cmake --install . --config Release
# 
# Available architectures (-A ...) are: Win32, x64, ARM, ARM64
#
# Basic instructions for out-of-source build on Linux (gcc or clang)
# ------------------------------------------------------------------
# Needs Lua from OneLuaPro/lua built for Linux. The module goes to
# <lua-prefix>/lib/lua/X.Y as lcomplex.so.
# mkdir build && cd build
# cmake .. -DCMAKE_BUILD_TYPE=Release -DLUA_HINTS=<lua-prefix>
# cmake --build . [--verbose]
# cmake --install .

# ------------------------------------------------------------------------------
# General definitions
cmake_minimum_required(VERSION 3.23 FATAL_ERROR)

# ------------------------------------------------------------------------------
# find liblua installation and version info
if(NOT LUA_HINTS)
  if(WIN32)
    set(LUA_HINTS "c:/Apps")
  endif()
endif()
find_package(liblua REQUIRED CONFIG HINTS ${LUA_HINTS})
if(liblua_FOUND)
  message(STATUS "liblua version        : ${liblua_VERSION}")
  message(STATUS "liblua install prefix : ${LIBLUA_INSTALLDIR}")
  message(STATUS "liblua include dir    : ${LIBLUA_INCLUDEDIR}")
  message(STATUS "liblua lib dir        : ${LIBLUA_LIBDIR}")
else()
  message(FATAL_ERROR "Unable to find liblua version ${liblua_VERSION}.")
endif()
# Note: liblua_VERSION is set by find_package() directly. LIBLUA_INSTALLDIR,
# LIBLUA_INCLUDEDIR and LIBLUA_LIBDIR are set by libluaConfigVersion.cmake in
# <prefix>/share/cmake/liblua.

# ------------------------------------------------------------------------------
# Installation prefix directory - automatically set from find_package()
# Needs to be defined before project definition statement - for whatever reason
if(NOT CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX ${LIBLUA_INSTALLDIR})
endif()

# ------------------------------------------------------------------------------
# Project definition. The version number also appears in lcomplex._VERSION and in
# lcomplex.html.
project(lcomplex VERSION 1.2.2 LANGUAGES C)

# ------------------------------------------------------------------------------
# Other settings
set(CMAKE_VERBOSE_MAKEFILE ON)
if(NOT CMAKE_BUILD_TYPE)
  # Visual Studio generators irgore this setting
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
# create valiable with upper-case content out of CMAKE_BUILD_TYPE
string(TOUPPER ${CMAKE_BUILD_TYPE} CMAKE_BUILD_TYPE_UC)

# ------------------------------------------------------------------------------
# Setup GNU-alike installatin directories
# Always "lib", also where GNUInstallDirs would choose "lib64" (some Linux
# distributions): Lua searches C modules in <prefix>/lib/lua/X.Y
set(CMAKE_INSTALL_LIBDIR "lib" CACHE PATH "Object code libraries (lib)")
include (GNUInstallDirs)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/${CMAKE_INSTALL_BINDIR})
set(INSTALL_LIBDIR
  ${CMAKE_INSTALL_LIBDIR} CACHE PATH "Installation directory for libraries")
set(INSTALL_BINDIR
  ${CMAKE_INSTALL_BINDIR} CACHE PATH "Installation directory for executables")
set(INSTALL_INCLUDEDIR
  ${CMAKE_INSTALL_INCLUDEDIR} CACHE PATH "Installation directory for header files")
set(INSTALL_DOCDIR
  ${CMAKE_INSTALL_DOCDIR} CACHE PATH "Installation directory for documentation")
set(INSTALL_MANDIR
  ${CMAKE_INSTALL_MANDIR} CACHE PATH "Installation directory for manpages")
set(INSTALL_DATAROOTDIR
  ${CMAKE_INSTALL_DATAROOTDIR} CACHE PATH "Installation directory for data")
# Lua-specific installation dirs
set(INSTALL_TOP_CDIR
  ${INSTALL_LIBDIR}/lua/${liblua_VERSION_MAJOR}.${liblua_VERSION_MINOR})

# ------------------------------------------------------------------------------
# Report to user
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C compiler flags: ${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_${CMAKE_BUILD_TYPE_UC}}")

# ------------------------------------------------------------------------------
# lcomplex DLL
add_library(lcomplex SHARED)
# setup lua include directory
target_include_directories(lcomplex PRIVATE ${LIBLUA_INCLUDEDIR})
# setup platform-specific sources, compile and linker options
if(WIN32 AND NOT MinGW)
  target_compile_definitions(lcomplex PRIVATE LUA_BUILD_AS_DLL LUA_LIB
    _WINDLL _CRT_SECURE_NO_WARNINGS)
  target_link_directories(lcomplex PRIVATE ${LIBLUA_LIBDIR})
  target_link_libraries(lcomplex PRIVATE liblua.lib)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # Strict C11 (-std=c11, not gnu11): no GNU extensions, and gcc does not
  # contract a*b+c into an FMA
  set_target_properties(lcomplex PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    PREFIX ""				# module name: lcomplex.so
  )
  # No liblua to link: the Lua API comes from the interpreter, which exports
  # its symbols (-Wl,-E). Only libm for the complex functions.
  target_link_libraries(lcomplex PRIVATE m)
else()
  message(FATAL_ERROR "Only Windows and Linux are supported.")
endif()
# Floating-point model, set here and not taken from the flags passed in
# (target options come after CMAKE_C_FLAGS on the command line): precise,
# and no contraction of a*b+c into an FMA, so that '*' and '/' give the
# same bits as numlu on every compiler and processor. The source adds
# pragmas and stops on fast-math.
# icx warns that the contraction switch overrides the one implied by
# precise; that is intended, so the warning is switched off.
if(CMAKE_C_COMPILER_ID MATCHES "IntelLLVM")
  if(WIN32)
    target_compile_options(lcomplex PRIVATE
      /fp:precise /Qfma- -Wno-overriding-option)
  else()
    target_compile_options(lcomplex PRIVATE
      -ffp-model=precise -ffp-contract=off -Wno-overriding-option)
  endif()
elseif(MSVC)
  target_compile_options(lcomplex PRIVATE /fp:precise)
else()
  target_compile_options(lcomplex PRIVATE -ffp-contract=off)
endif()
# plattform-independend sources
target_compile_definitions(lcomplex PRIVATE
  LCOMPLEX_VERSION=${PROJECT_VERSION})
target_sources(lcomplex PRIVATE src/lcomplex.c)
# Install
# (RUNTIME: the DLL on Windows, LIBRARY: the .so on Linux)
install(TARGETS lcomplex
  RUNTIME DESTINATION ${INSTALL_TOP_CDIR}
  LIBRARY DESTINATION ${INSTALL_TOP_CDIR}
)

# ------------------------------------------------------------------------------
# Install docs: lcomplex.html, created from README.md, and the test script
install(FILES test/test-lcomplex.lua DESTINATION ${INSTALL_DOCDIR})
find_program(PANDOC_EXECUTABLE pandoc DOC "Path to pandoc executable")
if(NOT PANDOC_EXECUTABLE)
  if(WIN32)
    message(FATAL_ERROR "Pandoc not found, it is needed to create lcomplex.html.")
  endif()
  message(STATUS "Pandoc not found, lcomplex.html is not created.")
  return()
endif()
set(LCOMPLEX_HTML "${CMAKE_CURRENT_BINARY_DIR}/lcomplex.html")
add_custom_command(
  OUTPUT "${LCOMPLEX_HTML}"
  COMMAND ${PANDOC_EXECUTABLE} README.md -f gfm -t html5 -s
  --shift-heading-level-by=-1 --toc --toc-depth=2
  --metadata lang=en "--metadata=date:Version ${PROJECT_VERSION}"
  --embed-resources --css doc/lcomplex.css -o "${LCOMPLEX_HTML}"
  DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
  "${CMAKE_CURRENT_SOURCE_DIR}/doc/lcomplex.css"
  "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  COMMENT "Converting README.md to lcomplex.html"
  VERBATIM
)
add_custom_target(lcomplex_doc ALL DEPENDS "${LCOMPLEX_HTML}")
install(FILES "${LCOMPLEX_HTML}" DESTINATION ${INSTALL_DOCDIR})
