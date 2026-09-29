//
// Created by rohit on 9/1/26.
//

#include "slipstream/codec/stream_decoder.h"
#include "slipstream/codec/decoder.h"
#include "slipstream/codec/protocol.h"

#include <stdexcept>

namespace slipstream::codec
{

    void StreamDecoder::push(std::span<const std::byte> bytes)
    {
        buffer_.insert(
            buffer_.end(),
            bytes.begin(),
            bytes.end()
        );
    }


    bool StreamDecoder::has_frame() const
    {
        // We don't even have a complete header yet.
        if (buffer_.size() < HEADER_SIZE) {
            return false;
        }

        const std::uint16_t body_len =
            read_u16(
                std::span<const std::byte>{
                    buffer_.data(),
                    buffer_.size()
                }
            );

        const std::size_t frame_size =
            HEADER_SIZE + body_len;

        return buffer_.size() >= frame_size;
    }


    std::vector<std::byte>
    StreamDecoder::pop_frame()
    {
        if (!has_frame()) {
            throw std::runtime_error(
                "No complete frame available"
            );
        }

        const std::uint16_t body_len =
            read_u16(
                std::span<const std::byte>{
                    buffer_.data(),
                    buffer_.size()
                }
            );

        const std::size_t frame_size =
            HEADER_SIZE + body_len;

        std::vector<std::byte> frame(
            buffer_.begin(),
            buffer_.begin() + frame_size
        );

        buffer_.erase(
            buffer_.begin(),
            buffer_.begin() + frame_size
        );

        return frame;
    }

}
