#pragma once

#include "app/reset_button.h"
#include "storage/nvs_settings_store.h"

[[noreturn]] void factoryReset(NvsSettingsStore& store, const ResetButton& button);
