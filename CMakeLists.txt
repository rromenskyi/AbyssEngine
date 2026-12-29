cmake_minimum_required(VERSION 3.20)

if (NOT DEFINED VCPKG_TARGET_TRIPLET) # It has its own module for FFmpeg, which knows how to link it statically
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
endif ()

project(AbyssEngine)

enable_testing()

set(BUILD_SHARED_LIBS OFF)
set(CMAKE_DISABLE_SOURCE_CHANGES ON)
set(CMAKE_DISABLE_IN_SOURCE_BUILD ON)
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif ()
set(CMAKE_C_STANDARD 99)
set(CMAKE_DISABLE_SOURCE_CHANGES ON)
set(CMAKE_DISABLE_IN_SOURCE_BUILD ON)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

function(setup_source_groups curdir)
    file(GLOB children RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/${curdir} ${curdir}/*)
    foreach (child ${children})
        if (IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${curdir}/${child})
            setup_source_groups(${curdir}/${child})
        else ()
            string(REPLACE "/" "\\" group_name ${curdir})
            source_group(${group_name} FILES ${curdir}/${child})
        endif ()
    endforeach ()
endfunction()

#turn on all warnings
if (CMAKE_C_COMPILER_ID MATCHES "Clang" OR CMAKE_C_COMPILER_ID MATCHES "GNU")
    # Functions without a header would get wrong types, which is only a warning for older compilers
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Wpedantic -Werror=implicit-function-declaration")
endif ()

if (CMAKE_C_COMPILER_ID MATCHES "MSVC")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /W4 /we4013")
endif ()

if (CMAKE_C_COMPILER_ID MATCHES "Clang")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-gnu-zero-variadic-macro-arguments")
endif ()

if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin" AND NOT DEFINED VCPKG_TARGET_TRIPLET)
    # Homebrew ships libarchive keg only, include dirs have to be set manually
    execute_process(
            COMMAND brew --prefix libarchive
            OUTPUT_VARIABLE LIBARCHIVE_PREFIX
            OUTPUT_STRIP_TRAILING_WHITESPACE
            COMMAND_ERROR_IS_FATAL ANY
    )
    set(LibArchive_INCLUDE_DIR "${LIBARCHIVE_PREFIX}/include")
endif ()

find_package(SDL3 3.4 REQUIRED CONFIG)
get_target_property(SDL3_INCLUDE_DIRS SDL3::Headers INTERFACE_INCLUDE_DIRECTORIES) # For the tests, which do not link it
include_directories(${SDL3_INCLUDE_DIRS})

find_package(ZLIB REQUIRED)
include_directories(${ZLIB_INCLUDE_DIRS})

find_package(LibArchive REQUIRED)
include_directories(${LibArchive_INCLUDE_DIR})

find_package(FFMPEG COMPONENTS AVCODEC AVFORMAT AVUTIL SWSCALE SWRESAMPLE REQUIRED)
include_directories(${FFMPEG_INCLUDE_DIRS})

#add_compile_options(-fsanitize=address -g)
#add_link_options(-fsanitize=address)

add_executable(${PROJECT_NAME} WIN32)
target_sources(${PROJECT_NAME} PRIVATE src/AbyssEngine.c)
add_subdirectory(src)
setup_source_groups(src)

# The program writes this file at the first start
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/content/abyss.ini)
file(READ content/abyss.ini ABYSS_INI)
string(REPLACE "\\" "\\\\" ABYSS_INI "${ABYSS_INI}")
string(REPLACE "\"" "\\\"" ABYSS_INI "${ABYSS_INI}")
string(REPLACE "\r" "" ABYSS_INI "${ABYSS_INI}")
string(REPLACE "\n" "\\n\"\n    \"" ABYSS_INI "${ABYSS_INI}")
configure_file(cmake/ConfigurationTemplate.h.in generated/ConfigurationTemplate.h @ONLY)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_BINARY_DIR}/generated)

# Published builds have a number, and look for newer ones
if (DEFINED ABYSS_VERSION_TEXT)
    target_compile_definitions(${PROJECT_NAME} PRIVATE ABYSS_VERSION_TEXT="${ABYSS_VERSION_TEXT}")
endif ()
if (DEFINED ABYSS_BUILD_NUMBER)
    target_compile_definitions(${PROJECT_NAME} PRIVATE ABYSS_BUILD_NUMBER=${ABYSS_BUILD_NUMBER})
endif ()


if (WIN32)
    set(ADDITIONAL_LIBRARIES ws2_32)
endif ()

if (APPLE)
    find_library(OSX_VIDEOTOOLBOX VideoToolbox)
    find_library(OSX_COREMEDIA CoreMedia)
    find_library(OSX_SECURITY Security)
    find_library(OSX_COREGRAPHICS CoreGraphics)
    set(ADDITIONAL_LIBRARIES
            ${OSX_VIDEOTOOLBOX}
            ${OSX_COREMEDIA}
            ${OSX_SECURITY}
            ${OSX_COREGRAPHICS}
    )
elseif (UNIX)
    set(ADDITIONAL_LIBRARIES "m")
endif ()

target_link_libraries(AbyssEngine
        SDL3::SDL3
        ${ZLIB_LIBRARIES}
        ${LibArchive_LIBRARIES}
        ${FFMPEG_LIBRARIES}
        ${ADDITIONAL_LIBRARIES}
)

if (NOT DEFINED GITHUB_ACTIONS)
    if (UNIX)
        # Find clang-format executable
        find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format)

        # Check if clang-format executable is found
        if (NOT CLANG_FORMAT_EXECUTABLE)
            message(FATAL_ERROR "clang-format not found. Please install clang-format or specify its path manually.")
        endif ()

        # Find all C and H files in the src directory
        file(GLOB_RECURSE ALL_SOURCE_FILES "${CMAKE_SOURCE_DIR}/src/*.c" "${CMAKE_SOURCE_DIR}/src/*.h")

        # Define a custom target and command to run clang-format
        add_custom_target(
                clang-format
                COMMAND ${CLANG_FORMAT_EXECUTABLE} -i ${ALL_SOURCE_FILES}
                COMMENT "Running clang-format on all C and H files"
                VERBATIM
        )
    endif ()
endif ()

if (APPLE)
    if (NOT DEFINED GITHUB_ACTIONS)
        # Add the clang-format target as a dependency for Xcode
        add_dependencies(${PROJECT_NAME} clang-format)
    endif ()

    if (NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
        file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/extra/macos/" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/AbyssEngine.app/Contents/Resources")
    endif ()
    set_target_properties(AbyssEngine PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_BUNDLE_NAME "Abyss Engine"
            MACOSX_BUNDLE_BUNDLE_VERSION "0.1"
            PRODUCT_BUNDLE_IDENTIFIER "com.abyssengine"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.abyssengine"
            MACOSX_BUNDLE_ICON_FILE "icon.icns"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/extra/macos/MacOSXBundleInfo.plist.in"
            MACOSX_BUNDLE_COPYRIGHT "(c) 2023 Timothy Sarbin"
    )

    if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
        if (NOT DEFINED ABYSS_BUILD_NUMBER)
            set(ABYSS_IOS_BUILD 1)
        else ()
            set(ABYSS_IOS_BUILD ${ABYSS_BUILD_NUMBER})
        endif ()
        set_target_properties(AbyssEngine PROPERTIES
                MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/extra/ios/Info.plist.in"
                # Xcode replaces the family in the plist by its own setting, which is the iPhone
                XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "2"
                MACOSX_BUNDLE_GUI_IDENTIFIER "com.abyssengine.ipad"
        )
        file(GLOB ABYSS_IOS_ICONS "${CMAKE_SOURCE_DIR}/extra/ios/*.png")
        add_custom_command(TARGET AbyssEngine POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ABYSS_IOS_ICONS} $<TARGET_BUNDLE_DIR:AbyssEngine>)
        enable_language(OBJC)
        target_sources(AbyssEngine PRIVATE src/ios/SceneDelegate.m)
        set_source_files_properties(src/ios/SceneDelegate.m PROPERTIES COMPILE_FLAGS "-fobjc-arc")
        target_link_libraries(AbyssEngine "-framework UIKit")
    endif ()

    set_source_files_properties("extra/macos/icon.icns" PROPERTIES
            MACOSX_PACKAGE_LOCATION "Resources"
    )

    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Install path prefix, prepended onto install directories" FORCE)
else ()
    add_custom_command(TARGET AbyssEngine POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/content $<TARGET_FILE_DIR:AbyssEngine>)
endif ()


if (NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    add_subdirectory(tests)
endif ()

#include(InstallRequiredSystemLibraries)
#
#install(TARGETS AbyssEngine
#        RUNTIME DESTINATION dist
#        BUNDLE DESTINATION ../MacOS
#)
#
#set(CPACK_PACKAGE_NAME "AbyssEngine")
#set(CPACK_BUNDLE_NAME "AbyssEngine")
#set(CPACK_BUNDLE_PLIST "${CMAKE_SOURCE_DIR}/extra/macos/MacOSXBundleInfo.plist.in")
#set(CPACK_BUNDLE_ICON "${CMAKE_SOURCE_DIR}/extra/macos/icon.icns")
#set(CPACK_PACKAGE_VENDOR "AbyssEngine Developers")
#set(CPACK_PACKAGE_VERSION_MAJOR 0)
#set(CPACK_PACKAGE_VERSION_MINOR 1)
#set(CPACK_PACKAGE_VERSION_PATCH 0)
#set(CPACK_NSIS_MUI_ICON "@CMake_SOURCE_DIR@/extra/icon.ico")
#include(CPack)
