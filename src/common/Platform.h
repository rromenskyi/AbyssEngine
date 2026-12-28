#ifndef ABYSS_PLATFORM_H
#define ABYSS_PLATFORM_H

// iPads have the same compiler and most of the system of a Mac, but no mouse, no other programs and no free choice of
// folders
#ifdef __APPLE__
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#define ABYSS_IOS
#else // TARGET_OS_IPHONE
#define ABYSS_MACOS
#endif // TARGET_OS_IPHONE
#endif // __APPLE__

#endif // ABYSS_PLATFORM_H
