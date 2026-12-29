# Static libraries for the published build
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME Linux)
set(VCPKG_BUILD_TYPE release)

# The port leaves out what depends on the computer that builds it. SDL only looks for these libraries when the game
# starts, so it also runs without them. Most systems have no sound without the first one.
if (PORT STREQUAL "sdl3")
    set(VCPKG_CMAKE_CONFIGURE_OPTIONS
            -DSDL_PULSEAUDIO=ON
            -DSDL_X11_XCURSOR=ON
            -DSDL_X11_XFIXES=ON
            -DSDL_X11_XINPUT=ON
            -DSDL_X11_XRANDR=ON
            -DSDL_X11_XSCRNSAVER=ON
    )
endif ()
