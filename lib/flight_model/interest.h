#pragma once

#include "aircraft.h"

enum class Interest
{
    Rare,
    Passenger,
    Other,
};

Interest interestOf(const Aircraft& aircraft);
