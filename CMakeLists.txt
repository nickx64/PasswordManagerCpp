cmake_minimum_required(VERSION 3.21)
project(PasswordManager LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Project-wide settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Put all binaries (and DLLs on Windows) in the same directory so the app
# can find Qt's plugins and libpq.dll at runtime.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# ---------------------------------------------------------------------------
# Dependency discovery
#
# The recommended way to build on Windows is via vcpkg in manifest mode (see
# vcpkg.json + CMakePresets.json). On macOS / Linux the project also works
# with system / Homebrew-provided Qt6 and libpqxx as long as they can be
# located via CMAKE_PREFIX_PATH or the CMAKE_TOOLCHAIN_FILE.
#
# Pass `-DCMAKE_PREFIX_PATH=...` (or set the env var) if Qt or libpqxx are
# installed in a non-standard location. Do NOT hard-code absolute paths in
# this file.
# ---------------------------------------------------------------------------

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# libpqxx ships a CMake config package (`libpqxxConfig.cmake`) when installed
# via vcpkg, recent Homebrew versions, and most Linux distros. Prefer it.
find_package(libpqxx CONFIG QUIET)

if(NOT libpqxx_FOUND)
    # Fall back to pkg-config (common on Linux / older Homebrew installs).
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(PQXX QUIET IMPORTED_TARGET libpqxx)
    endif()

    if(NOT PQXX_FOUND)
        # Last resort: locate the headers + library by hand. This path covers
        # manual installs where neither a CMake config nor pkg-config is
        # available (e.g. a hand-built libpqxx on Windows without vcpkg).
        find_path(PQXX_INCLUDE_DIR pqxx/pqxx
            HINTS ENV PQXX_ROOT ENV LIBPQXX_ROOT
            PATH_SUFFIXES include)
        find_library(PQXX_LIBRARY
            NAMES pqxx libpqxx pqxx_static
            HINTS ENV PQXX_ROOT ENV LIBPQXX_ROOT
            PATH_SUFFIXES lib)

        if(NOT PQXX_INCLUDE_DIR OR NOT PQXX_LIBRARY)
            message(FATAL_ERROR
                "Could not find libpqxx. On Windows install it through vcpkg "
                "(see vcpkg.json and CMakePresets.json). On macOS/Linux install "
                "it via your package manager (e.g. `brew install libpqxx` or "
                "`apt install libpqxx-dev`) or set CMAKE_PREFIX_PATH / "
                "PQXX_ROOT to point at your installation.")
        endif()

        add_library(pqxx_imported UNKNOWN IMPORTED)
        set_target_properties(pqxx_imported PROPERTIES
            IMPORTED_LOCATION "${PQXX_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${PQXX_INCLUDE_DIR}")
    endif()
endif()

# libpqxx links against libpq. Some packages do this transitively, but we
# request it explicitly so that manual installs also work.
find_package(PostgreSQL REQUIRED)

# ---------------------------------------------------------------------------
# Target
# ---------------------------------------------------------------------------
set(PASSWORD_MANAGER_SOURCES
    main.cpp
    User.cpp
    UserManager.cpp
    mainWindow.cpp
    mainWindow.h
    mainWindow.ui
    registration.cpp
    registration.h
    registration.ui
    login.cpp
    login.h
    login.ui
    options.cpp
    options.h
    options.ui)

add_executable(PasswordManager ${PASSWORD_MANAGER_SOURCES})

target_link_libraries(PasswordManager PRIVATE Qt6::Widgets PostgreSQL::PostgreSQL)

if(TARGET libpqxx::pqxx)
    target_link_libraries(PasswordManager PRIVATE libpqxx::pqxx)
elseif(TARGET PkgConfig::PQXX)
    target_link_libraries(PasswordManager PRIVATE PkgConfig::PQXX)
else()
    target_link_libraries(PasswordManager PRIVATE pqxx_imported)
endif()

# ---------------------------------------------------------------------------
# Windows-specific behaviour
# ---------------------------------------------------------------------------
if(WIN32)
    # MSVC needs UTF-8 sources/exec charset to handle the Polish strings in
    # the UI files correctly.
    if(MSVC)
        target_compile_options(PasswordManager PRIVATE /utf-8 /W3 /permissive-)
        target_compile_definitions(PasswordManager PRIVATE
            _CRT_SECURE_NO_WARNINGS
            NOMINMAX
            WIN32_LEAN_AND_MEAN)
    endif()

    # Run windeployqt after build so the produced `bin/` directory contains a
    # self-contained, runnable application (Qt platform plugin, styles, etc.).
    # This makes "F5 to run" work out of the box from Visual Studio / CLion.
    find_program(WINDEPLOYQT_EXECUTABLE
        NAMES windeployqt windeployqt.exe
        HINTS "${Qt6_DIR}/../../../bin" "${Qt6_DIR}/../../bin")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET PasswordManager POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                    --no-translations
                    --no-system-d3d-compiler
                    --no-opengl-sw
                    "$<TARGET_FILE:PasswordManager>"
            COMMENT "Running windeployqt to bundle Qt runtime")
    else()
        message(STATUS
            "windeployqt not found - the built executable will require Qt's "
            "DLLs to be available on PATH at runtime.")
    endif()
endif()

# ---------------------------------------------------------------------------
# Install rules
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS PasswordManager
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE  DESTINATION .)
