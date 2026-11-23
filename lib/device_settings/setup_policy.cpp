#include "setup_policy.h"

bool shouldOpenPortal(bool hasSettings, bool hasSavedWifi, bool setupRequested)
{
    return setupRequested || !hasSettings || !hasSavedWifi;
}
