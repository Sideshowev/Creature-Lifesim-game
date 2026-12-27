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
#endif
