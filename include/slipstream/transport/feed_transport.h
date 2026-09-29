#pragma once

#include "slipstream/market_types.h"

#include <functional>

class IFeedTransport
{
public:
    virtual ~IFeedTransport() = default;

    virtual void start(
        std::function<void(const Quote&)> on_message
    ) = 0;

    virtual void stop() = 0;
};