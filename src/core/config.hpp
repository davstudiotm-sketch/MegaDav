#pragma once

#include <Geode/Geode.hpp>

#ifndef MEGADAV_TPS
#if defined(GEODE_IS_IOS)
#define MEGADAV_TPS 0
#else
#define MEGADAV_TPS 1
#endif
#endif

#ifndef MEGADAV_EXTRAPOLATE
#define MEGADAV_EXTRAPOLATE 1
#endif
