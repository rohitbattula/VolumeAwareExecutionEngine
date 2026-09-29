#pragma once

#include "slipstream/market_types.h"

#include <functional>

class IOeTransport
{
public:
    virtual ~IOeTransport() = default;

    virtual void start(std::function<void(const Trade&)> on_message) = 0;

    virtual void stop() = 0;
};