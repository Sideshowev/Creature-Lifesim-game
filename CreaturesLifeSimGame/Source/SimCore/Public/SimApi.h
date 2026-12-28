// Marks what code outside the simulation core may call.
//
// In the Unreal editor every module is its own library, and only what is
// marked SIMCORE_API can be used from another one. Unreal's build tool gives
// it its meaning. Built without Unreal it means nothing.
//
// Put it on every class in Public/, on every struct that has a function in a
// .cpp file, and on every function in a namespace that is not inline.

#pragma once

#ifndef SIMCORE_API
#define SIMCORE_API
#elif !defined(DLLEXPORT) && defined(_MSC_VER)
// Unreal's build tool has set SIMCORE_API to DLLEXPORT or DLLIMPORT, but those
// two words get their meaning from Unreal's own headers, which this code does
// not include. Give them the same meaning Unreal's WindowsPlatform.h does.
#define DLLEXPORT __declspec(dllexport)
#define DLLIMPORT __declspec(dllimport)
#endif
