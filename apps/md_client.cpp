#include "slipstream/csv_reader.h"
#include "slipstream/csv_parser.h"
#include "slipstream/replayScheduler.h"
#include "slipstream/timestamp.h"
#include "slipstream/codec/encoder.h"
#include "slipstream/net/tcp_client.h"

#include <iostream>
#include <array>
#include <cstddef>
#include <span>

int main(int argc, char* argv[]) {

    std::uint64_t sync_interval_ms = 5000;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--sync-interval-ms") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--sync-interval-ms requires a value");
            }

            sync_interval_ms = std::stoull(argv[++i]);
        } else {
            throw std::runtime_error("Unknown argument: " + arg);
        }
    }


    TcpClient client{
        "127.0.0.1",
        14200
    };

    std::cout << "Connected to Slipstream\n";

    CSVReader reader{"../Quotes_and_Trades.csv"};

    std::string line;

    // Read the FIRST data row in the entire CSV.
    if (!reader.next(line)) {
        std::cerr << "CSV contains no data\n";
        return 1;
    }

    auto first_columns = CSVParser::split(line);

    // This is the common historical epoch.
    auto csv_start = parseTimestamp(first_columns[0]);

    ReplayScheduler scheduler{csv_start, sync_interval_ms};

    // Process the first row if it happens to be a quote.
    if (CSVParser::is_quote(first_columns)) {
        Quote quote = CSVParser::parse_quote(first_columns);

        scheduler.wait_until(quote.timestamp);

        std::array<std::byte, 128> buffer{};
        const std::size_t bytes_written = slipstream::codec::encode_quote(quote, buffer);

        client.send_all(
            std::span<const std::byte>{
                buffer.data(),
                bytes_written
            }
        );

        std::cout
            << "[Quote]"
            << " ts=" << quote.timestamp.count()
            << " symbol=" << quote.symbol
            << " bid=" << quote.bidPrice
            << " x " << quote.bidQty
            << " ask=" << quote.askPrice
            << " x " << quote.askQty
            << '\n';

    }

    // Process the rest of the CSV.
    while (reader.next(line)) {
        auto columns = CSVParser::split(line);

        if (!CSVParser::is_quote(columns)) {
            continue;
        }

        Quote quote = CSVParser::parse_quote(columns);

        scheduler.wait_until(quote.timestamp);

        std::array<std::byte, 128> buffer{};

        const std::size_t bytes_written = slipstream::codec::encode_quote(quote, buffer);

        client.send_all(
            std::span<const std::byte>{
                buffer.data(),
                bytes_written
            }
        );

        std::cout
            << "[Quote]"
            << " ts=" << quote.timestamp.count()
            << " symbol=" << quote.symbol
            << " bid=" << quote.bidPrice
            << " x " << quote.bidQty
            << " ask=" << quote.askPrice
            << " x " << quote.askQty
            << '\n';
    }


}
