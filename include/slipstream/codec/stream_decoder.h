//
// Created by rohit on 9/1/26.
//

#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace slipstream::codec
{
    class StreamDecoder
    {
    public:
        void push(std::span<const std::byte> bytes);

        bool has_frame() const;

        std::vector<std::byte> pop_frame();

    private:
        std::vector<std::byte> buffer_;
    };

}
