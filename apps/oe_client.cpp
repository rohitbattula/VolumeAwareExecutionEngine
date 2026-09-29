#include "slipstream/csv_reader.h"
#include "slipstream/csv_parser.h"
#include "slipstream/timestamp.h"
#include "slipstream/replayScheduler.h"

#include "slipstream/codec/encoder.h"
#include "slipstream/codec/decoder.h"
#include "slipstream/codec/stream_decoder.h"
#include "slipstream/codec/protocol.h"

#include "slipstream/net/tcp_client.h"

#include <iostream>
#include <array>
#include <cstddef>
#include <span>
#include <atomic>
#include <thread>

int main(int argc, char* argv[])
{
    std::uint64_t sync_interval_ms = 5000;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--sync-interval-ms") {
            if (i + 1 >= argc) {
                throw std::runtime_error(
                    "--sync-interval-ms requires a value"
                );
            }

            sync_interval_ms = std::stoull(argv[++i]);
        }
        else {
            throw std::runtime_error(
                "Unknown argument: " + arg
            );
        }
    }

    CSVReader reader{"../Quotes_and_Trades.csv"};

    TcpClient client{
        "127.0.0.1",
        14300
    };

    std::atomic<bool> receiver_running{true};

    std::thread receiver_thread([&]() {
        slipstream::codec::StreamDecoder decoder;

        std::array<std::byte, 4096> recv_buffer{};

        while (receiver_running.load()) {
            const ssize_t received =
                client.recv_some(recv_buffer);

            if (received < 0) {
                std::cerr << "OE recv failed\n";
                break;
            }

            if (received == 0) {
                std::cout
                    << "Slipstream closed OE connection\n";
                break;
            }

            decoder.push(
                std::span<const std::byte>{
                    recv_buffer.data(),
                    static_cast<std::size_t>(received)
                }
            );

            while (decoder.has_frame()) {
                auto frame = decoder.pop_frame();

                if (frame.size() < 4) {
                    std::cerr << "Invalid frame\n";
                    continue;
                }

                const auto msg_type =
                    static_cast<slipstream::codec::MessageType>(
                        std::to_integer<std::uint8_t>(
                            frame[2]
                        )
                    );

                switch (msg_type) {
                    case slipstream::codec::MessageType::NewOrder: {
                        NewOrder order =
                            slipstream::codec::decode_new_order(
                                frame
                            );

                        std::cout
                            << "[NewOrder]"
                            << " id="
                            << order.client_order_id
                            << " trade_id="
                            << order.trade_id
                            << " status="
                            << order.status
                            << " side="
                            << order.side
                            << " qty="
                            << order.qty
                            << " px="
                            << order.limit_price
                            << '\n';

                        break;
                    }

                    case slipstream::codec::MessageType::Heartbeat: {
                        Heartbeat heartbeat =
                            slipstream::codec::decode_heartbeat(
                                frame
                            );

                        std::cout
                            << "[Heartbeat]"
                            << " ts="
                            << heartbeat.timestamp.count()
                            << '\n';

                        break;
                    }

                    case slipstream::codec::MessageType::SessionControl: {
                        SessionControl session =
                            slipstream::codec::decode_session_control(
                                frame
                            );

                        const char* state_text = "UNKNOWN";

                        switch (session.state) {
                            case SessionState::Open:
                                state_text = "OPEN";
                                break;

                            case SessionState::Halt:
                                state_text = "HALT";
                                break;

                            case SessionState::Close:
                                state_text = "CLOSE";
                                break;
                        }

                        std::cout
                            << "[SessionControl]"
                            << " state="
                            << state_text
                            << " ts="
                            << session.timestamp.count()
                            << '\n';

                        break;
                    }

                    default:
                        std::cerr
                            << "Unknown message type: "
                            << static_cast<int>(msg_type)
                            << '\n';

                        break;
                }
            }
        }
    });

    std::cout << "Connected to Slipstream OE\n";

    std::string line;

    if (!reader.next(line)) {
        std::cerr << "CSV contains no data\n";

        receiver_running.store(false);
        client.shutdown();
        receiver_thread.join();

        return 1;
    }

    std::int64_t next_trade_id = 1;

    auto first_columns =
        CSVParser::split(line);

    auto csv_start =
        parseTimestamp(first_columns[0]);

    ReplayScheduler scheduler{
        csv_start,
        sync_interval_ms
    };

    if (CSVParser::is_trade(first_columns)) {
        Trade trade =
            CSVParser::parse_trade(first_columns);

        trade.aggressor = '?';
        trade.id = next_trade_id++;

        scheduler.wait_until(trade.timestamp);

        std::array<std::byte, 128> buffer{};

        const std::size_t bytes_written =
            slipstream::codec::encode_trade(
                trade,
                buffer
            );

        client.send_all(
            std::span<const std::byte>{
                buffer.data(),
                bytes_written
            }
        );

        std::cout
            << "[Trade]"
            << " id=" << trade.id
            << " ts=" << trade.timestamp.count()
            << " symbol=" << trade.symbol
            << " px=" << trade.price
            << " qty=" << trade.qty
            << '\n';
    }

    while (reader.next(line)) {
        auto columns =
            CSVParser::split(line);

        if (!CSVParser::is_trade(columns)) {
            continue;
        }

        Trade trade =
            CSVParser::parse_trade(columns);

        trade.aggressor = '?';
        trade.id = next_trade_id++;

        scheduler.wait_until(trade.timestamp);

        std::array<std::byte, 128> buffer{};

        const std::size_t bytes_written =
            slipstream::codec::encode_trade(
                trade,
                buffer
            );

        client.send_all(
            std::span<const std::byte>{
                buffer.data(),
                bytes_written
            }
        );

        std::cout
            << "[Trade]"
            << " id=" << trade.id
            << " ts=" << trade.timestamp.count()
            << " symbol=" << trade.symbol
            << " px=" << trade.price
            << " qty=" << trade.qty
            << '\n';
    }

    receiver_running.store(false);

    client.shutdown();

    receiver_thread.join();

    return 0;
}