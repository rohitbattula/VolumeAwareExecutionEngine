cmake_minimum_required(VERSION 4.3)
project(slipstream)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(
        slipstream_codec
        src/codec/encoder.cpp
        src/codec/decoder.cpp
        src/codec/stream_decoder.cpp
)

target_include_directories(
        slipstream_codec
        PUBLIC include
)

add_executable(md_client apps/md_client.cpp src/csv_reader.cpp src/csv_parser.cpp
        src/price.cpp src/timestamp.cpp src/replayScheduler.cpp src/net/tcp_client.cpp)

add_executable(oe_client apps/oe_client.cpp src/csv_reader.cpp src/csv_parser.cpp
        src/price.cpp src/timestamp.cpp src/replayScheduler.cpp src/net/tcp_client.cpp)

target_include_directories(md_client PRIVATE include)
target_include_directories(oe_client PRIVATE include)

target_link_libraries(md_client PRIVATE slipstream_codec)
target_link_libraries(oe_client PRIVATE slipstream_codec)

#slipstream
add_executable(
        slipstream apps/slipstream.cpp src/config.cpp src/l1_book.cpp src/rolling_vwap.cpp src/net/tcp_listener.cpp
        src/transport/tcp_feed_transport.cpp src/transport/tcp_oe_transport.cpp src/event_merger.cpp src/slipstream_engine.cpp
        src/decision_engine.cpp src/execution_stats.cpp
)

target_include_directories(
        slipstream
        PRIVATE include
)

target_link_libraries(
        slipstream
        PRIVATE slipstream_codec
)

#testing
enable_testing()
find_package(GTest REQUIRED)

add_executable(slipstream_tests tests/tests_stream_decoder.cpp tests/tests_codec.cpp
        tests/tests_price.cpp tests/tests_timestamp.cpp src/price.cpp src/timestamp.cpp src/rolling_vwap.cpp
        tests/tests_rolling_vwap.cpp src/l1_book.cpp tests/tests_l1_book.cpp src/config.cpp tests/tests_config.cpp
        tests/tests_decision_engine.cpp src/decision_engine.cpp)

target_include_directories(slipstream_tests PRIVATE include)
target_link_libraries(slipstream_tests PRIVATE GTest::gtest_main slipstream_codec)
include(GoogleTest)
gtest_discover_tests(slipstream_tests)