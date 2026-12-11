#pragma once
#if defined(_WIN32)
#if defined(DANSANDU_RADIANCE_BUILDING)
#define DANSANDU_RADIANCE_EXPORT __declspec(dllexport)
#else
#define DANSANDU_RADIANCE_EXPORT __declspec(dllimport)
#endif
#else
#define DANSANDU_RADIANCE_EXPORT __attribute__((visibility("default")))
#endif
