#pragma once

#include "app/reset_button.h"
#include "display/flight_display.h"
#include "storage/nvs_settings_store.h"

void watchSetupButton(NvsSettingsStore& store, ResetButton& button, FlightDisplay& display);
