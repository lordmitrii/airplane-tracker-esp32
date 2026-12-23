#pragma once

#include "layout.h"

// Written by the layout editor (just layout).
inline Layout panelLayout()
{
    Layout layout;
    layout.logoX = 1;
    layout.logoY = 1;
    layout.logoSize = 20;
    layout.airlineX = 1;
    layout.airlineY = 26;
    layout.airlineFont = 0;
    layout.modelX = 22;
    layout.modelY = 16;
    layout.modelFont = 0;
    layout.routeX = 22;
    layout.routeY = 1;
    layout.routeFont = 1;
    layout.altitudeRight = 63;
    layout.altitudeY = 16;
    layout.altitudeFont = 0;
    return layout;
}
