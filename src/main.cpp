#include "app/flight_display_app.h"

namespace
{
    FlightDisplayApp app;
}  // namespace

void setup()
{
    app.begin();
}

void loop()
{
    app.tick();
}
