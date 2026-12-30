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
#elif !defined(DLLEXPORT)
// Unreal's build tool spells SIMCORE_API with DLLEXPORT or DLLIMPORT, which
// come from an Unreal header this code does not include. These lines match
// Unreal's own exactly, so meeting that header later is no conflict.
#ifdef _WIN32
#define DLLEXPORT __declspec(dllexport)
#define DLLIMPORT __declspec(dllimport)
#else
#define DLLEXPORT __attribute__((visibility("default")))
#define DLLIMPORT __attribute__((visibility("default")))
#endif
#endif
