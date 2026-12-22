#pragma once

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

#include <utility>

inline void configurePanelPins(HUB75_I2S_CFG& config)
{
#if defined(BOARD_SEENGREAT_HUB75_S3)
    config.gpio = {
        5, 4, 6, 15, 7, 17,  // R1, G1, B1, R2, G2, B2
        8, 18, 10, 9, -1,    // A, B, C, D, E (unused on this panel)
        11, 13, 12,          // LAT, OE, CLK
    };
#endif
    // This panel has its green and blue channels swapped.
    std::swap(config.gpio.g1, config.gpio.b1);
    std::swap(config.gpio.g2, config.gpio.b2);
}
