#pragma once
#include "car.h"
#include "sales.h"

// One undoable step. Keeps everything needed to reverse (or repeat) it.
enum class ActionType
{
    ADD,
    DELETE_CAR,
    SELL
};

struct Action
{
    ActionType type = ActionType::ADD;
    Car car;         // the car that was added, deleted or sold
    SaleRecord sale; // only used when type == SELL
};
