# Slipstream — Volume-Aware Execution Engine

Slipstream is a C++20 execution engine that replays historical market data over TCP, maintains real-time market state, evaluates trades against configurable risk constraints, and sends execution decisions through a custom binary order-entry protocol.

The project models a simplified low-latency trading system with independent market-data and order-entry streams, timestamp-ordered event processing, session controls, heartbeat monitoring, graceful shutdown, and execution-performance reporting.

## Features

- C++20 implementation
- Raw TCP market-data and order-entry connections
- Independent MD and OE client processes
- Custom binary wire protocol
- Stateful stream framing across partial TCP reads
- Timestamp-ordered event merging
- Historical CSV replay with synchronized clocks
- Level-one order book maintenance
- Rolling VWAP calculation
- Volume-aware execution decisions
- Maximum-order-quantity enforcement
- Price-band validation
- Participation-rate constraints
- `OPEN`, `HALT`, and `CLOSE` session controls
- OE inactivity detection and heartbeat messages
- Graceful disconnect handling
- Execution statistics and rejection breakdown
- Tick-to-order latency percentiles
- Debug and optimized Release builds

## Architecture

```text
                         Quotes_and_Trades.csv
                                  |
                  +---------------+---------------+
                  |                               |
                  v                               v
             md_client                       oe_client
          quote replay                       trade replay
                  |                               |
                  | TCP                           | TCP
                  v                               v
       TcpFeedTransport                  TcpOeTransport
                  |                               |
                  v                               v
        StreamChannel<Quote>            StreamChannel<Trade>
                  |                               |
                  +---------------+---------------+
                                  |
                                  v
                            EventMerger
                     timestamp-ordered events
                                  |
                  +---------------+---------------+
                  |                               |
                  v                               v
              L1 Book                       Rolling VWAP
                  |                               |
                  +---------------+---------------+
                                  |
                                  v
                           DecisionEngine
                                  |
                                  v
                              NewOrder
                                  |
                                  | TCP
                                  v
                              oe_client
```

Slipstream uses separate threads for:

- Market-data reception
- Order-entry reception
- Event processing
- Interactive session control
- Heartbeat monitoring

The transport threads decode incoming frames and push market events into thread-safe channels. `EventMerger` consumes those channels and processes quotes and trades in timestamp order.

## Components

### `md_client`

The market-data client reads quote rows from the historical CSV file, replays them according to their timestamps, encodes them using the binary protocol, and sends them to Slipstream.

### `oe_client`

The order-entry client:

- Replays historical trades
- Sends encoded `Trade` messages to Slipstream
- Receives `NewOrder` decisions
- Receives heartbeat messages
- Receives session-control messages

### `slipstream`

The main executable:

- Accepts MD and OE connections
- Decodes and merges incoming events
- Maintains L1 and VWAP state
- Evaluates trades
- Sends accepted or rejected `NewOrder` messages
- Monitors OE inactivity
- Handles session controls
- Produces the final execution report

### `EventMerger`

`EventMerger` combines the independently arriving MD and OE streams while preserving event-time ordering.

The merger reads from:

```text
StreamChannel<Quote>
StreamChannel<Trade>
```

and dispatches whichever event has the earlier historical timestamp.

### `StreamChannel`

`StreamChannel` is the thread-safe handoff between transport threads and the event-processing thread.

It provides:

- Synchronized event insertion
- Blocking waits
- Queue inspection and removal
- End-of-stream signaling
- Condition-variable notification during shutdown

### `L1Book`

The L1 book stores the most recent best bid and best ask for the configured symbol.

### `RollingVWAP`

The rolling VWAP component maintains a time-windowed, quantity-weighted market price using quote data.

Prices are represented with fixed-point integers rather than floating-point values in the core processing path.

### `DecisionEngine`

The decision engine evaluates each eligible trade against the current market state and configured limits.

Checks include:

- Symbol validation
- Session state
- L1 availability
- VWAP warm-up
- Price-band constraints
- Maximum order quantity
- Participation limits
- Trade-side validation

Every evaluated trade produces a `NewOrder` result with either:

```text
A — accepted
R — rejected
```

## Binary protocol

TCP is a byte stream and does not preserve message boundaries. Slipstream therefore uses explicit message framing.

Each frame begins with a protocol header containing:

```text
body length
message type
protocol version
```

Supported message types include:

- `Quote`
- `Trade`
- `NewOrder`
- `Heartbeat`
- `SessionControl`

The stream decoder retains incomplete bytes between `recv()` calls. It emits a frame only after the complete header and body have arrived.

This handles:

- Partial headers
- Partial message bodies
- Multiple messages in one TCP read
- Frames split across several TCP reads

## Historical replay

Both clients read from the same CSV dataset and construct their replay clocks from the same initial historical timestamp.

For an event with timestamp `event_time`, its target replay time is conceptually:

```text
wall_start + (event_time - csv_start)
```

This preserves relative timing between independently replayed quotes and trades.

The clients may periodically resynchronize against their original wall-clock anchor to avoid accumulating timing drift.

## Session control

Slipstream accepts the following commands from standard input:

```text
OPEN
HALT
CLOSE
```

### `OPEN`

Trades are evaluated normally and produce `NewOrder` messages.

### `HALT`

The historical replay clock continues running.

During a halt:

- Quotes continue to update L1 state
- Quotes continue to update VWAP
- Trades continue arriving from the OE client
- Trades are ignored for execution decisions
- No new orders are generated

This means HALT pauses execution, not historical time.

### `CLOSE`

Slipstream:

1. Changes the engine state to closed
2. Sends a `SessionControl::Close` message
3. Stops both transports
4. Wakes blocking socket reads
5. Joins all worker threads
6. Prints the execution report
7. Exits cleanly

## Heartbeats

Slipstream tracks the most recent activity received from the OE connection using a monotonic clock.

If the OE connection remains inactive for at least five seconds, Slipstream:

1. Logs that the connection is stale
2. Sends a heartbeat to the OE client
3. Avoids sending another heartbeat until the configured interval has elapsed

The monotonic clock is used for elapsed-time measurement, while the heartbeat message contains a system-clock timestamp.

## Graceful shutdown

Either client disconnecting terminates the complete session.

```text
OE disconnect
    |
    v
OE receive loop ends
    |
    v
OE channel marked done
    |
    v
engine state becomes Closed
    |
    v
MD transport stopped
    |
    v
MD receive wakes and exits
    |
    v
EventMerger finishes
    |
    v
all threads join
    |
    v
execution report
```

The same behavior applies symmetrically when the MD client disconnects.

Transport shutdown uses socket `shutdown()` to wake threads blocked inside `recv()`.

The interactive control loop periodically checks both standard input and engine state, preventing shutdown from becoming stuck inside a blocking input operation.

## Tick-to-order latency

Slipstream measures decision-path tick-to-order latency as:

```text
begin processing an eligible trade
                |
                v
evaluate execution constraints
                |
                v
construct NewOrder
                |
                v
encode and send NewOrder
                |
                v
send operation completes
```

Latency samples use `std::chrono::steady_clock` and are stored in nanoseconds.

The final report presents:

- p50
- p99
- p99.9

Because timing begins inside `process_trade()`, the metric represents Slipstream’s decision and send path. It does not include network round-trip latency or time spent waiting in the input channels.

## Execution report

At shutdown, Slipstream prints a report similar to:

```text
========== EXECUTION REPORT ==========
Symbol:               SYNTH1
Trades evaluated:     1000
Accepted trades:      142
Rejected trades:      858
Accepted quantity:    11840
Participation:        8.2147%
Session VWAP:         101.2843
Average fill price:   101.2719
Slippage vs VWAP:     -1.2243 bps

Rejection breakdown:
  Warmup:             5
  Band:               744
  Participation:      22
  Max quantity:       0
  Unknown side:       87
  No L1:              0

Tick-to-order latency:
  p50:                <release result> us
  p99:                <release result> us
  p99.9:              <release result> us
======================================
```

The exact values depend on the dataset and configuration.

Slippage is reported as:

```text
(average accepted price - session VWAP)
--------------------------------------- × 10,000
              session VWAP
```

Because this summary intentionally combines buy and sell decisions, it represents a price difference from VWAP rather than a side-adjusted execution-quality score.

## Project structure

```text
slipstream/
├── apps/
│   ├── slipstream.cpp
│   ├── md_client.cpp
│   └── oe_client.cpp
├── include/slipstream/
│   ├── codec/
│   ├── net/
│   ├── transport/
│   ├── config.h
│   ├── csv_parser.h
│   ├── csv_reader.h
│   ├── decision_engine.h
│   ├── event_merger.h
│   ├── execution_stats.h
│   ├── l1_book.h
│   ├── market_types.h
│   ├── replayScheduler.h
│   ├── rolling_vwap.h
│   └── slipstream_engine.h
├── src/
├── tests/
├── Quotes_and_Trades.csv
├── run_clients.sh
└── CMakeLists.txt
```

The precise organization of implementation files may differ slightly depending on the current checkout.

## Requirements

- Linux
- A C++20-compatible compiler
- CMake
- POSIX sockets
- POSIX `poll()`
- pthread support

Example toolchain:

```text
GCC 11 or newer
CMake 3.20 or newer
```

## Building

### Debug build

```bash
cmake -S . -B cmake-build-debug \
    -DCMAKE_BUILD_TYPE=Debug

cmake --build cmake-build-debug
```

### Release build

```bash
cmake -S . -B cmake-build-release \
    -DCMAKE_BUILD_TYPE=Release

cmake --build cmake-build-release
```

Release mode should be used for latency measurements.

## Running

Place the historical input file at:

```text
Quotes_and_Trades.csv
```

Start Slipstream first:

```bash
./cmake-build-release/slipstream
```

Then start both replay clients:

```bash
./run_clients.sh
```

A suitable `run_clients.sh` is:

```bash
#!/bin/bash

cd "$(dirname "$0")/cmake-build-release" || exit 1

cleanup() {
    kill "${MD_PID:-}" "${OE_PID:-}" 2>/dev/null
}

trap cleanup EXIT INT TERM

./md_client > md_client.log 2>&1 &
MD_PID=$!

./oe_client > oe_client.log 2>&1 &
OE_PID=$!

echo "MD output: cmake-build-release/md_client.log"
echo "OE output: cmake-build-release/oe_client.log"

wait "$MD_PID"
wait "$OE_PID"
```

Make it executable:

```bash
chmod +x run_clients.sh
```

Monitor the clients independently:

```bash
tail -f cmake-build-release/md_client.log
```

```bash
tail -f cmake-build-release/oe_client.log
```

## Testing session controls

With Slipstream and both clients running, enter:

```text
HALT
```

Verify that quote processing continues but no new orders are generated.

Then enter:

```text
OPEN
```

Verify that future trades produce decisions again.

Finally, enter:

```text
CLOSE
```

Verify that:

- Both client connections close
- All threads exit
- The execution report prints
- Slipstream terminates without requiring another Enter press

## Testing disconnect handling

Test both directions independently.

### OE disconnect

1. Start Slipstream and both clients.
2. Terminate `oe_client`.
3. Verify that Slipstream stops the MD connection.
4. Verify that the execution report prints.
5. Verify that Slipstream exits.

### MD disconnect

1. Start Slipstream and both clients.
2. Terminate `md_client`.
3. Verify that Slipstream stops the OE connection.
4. Verify that the execution report prints.
5. Verify that Slipstream exits.

## Performance measurement

Run performance tests using:

- A Release build
- No debugger
- Minimal console output
- Client output redirected to log files
- A replay speed that does not create an unbounded processing backlog

Record:

## Performance results

Measured using an optimized Release build without an attached debugger.

| Metric | Result |
|---|---:|
| Trades evaluated | 226 |
| Accepted trades | 56 |
| Rejected trades | 170 |
| Accepted quantity | 5,100 |
| Participation | 2.2227% |
| Session VWAP | 101.3267 |
| Average fill price | 101.2871 |
| Slippage vs VWAP | -3.9082 bps |
| Tick-to-order p50 | 33.5120 µs |
| Tick-to-order p99 | 105.2360 µs |
| Tick-to-order p99.9 | 149.3020 µs |

Tick-to-order latency measures the internal decision path from the
beginning of eligible trade processing through completion of the
`NewOrder` TCP send. It excludes network round-trip latency.

## Design decisions

### Fixed-point prices

Prices use integer fixed-point representation in the processing path. This avoids floating-point ambiguity in protocol values and execution checks.

### Separate MD and OE connections

Market data and order entry operate independently, reflecting the separation commonly found in trading-system architectures.

### Internal session state

HALT behavior is enforced inside Slipstream rather than pausing the OE replay process. This preserves historical timing and keeps transport behavior separate from execution policy.

### Monotonic latency measurement

`steady_clock` is used for inactivity monitoring and latency measurement because elapsed-time calculations must not be affected by wall-clock adjustments.

### Explicit stream completion

Each channel has an explicit end-of-stream state. This lets blocked consumers wake and allows `EventMerger` to terminate deterministically.

### Joined threads

Worker threads are joined rather than detached so that no background thread can access a destroyed `SlipstreamEngine`.

## Limitations

This project is an educational execution-engine simulation rather than a production trading system.

Current limitations include:

- One configured symbol
- L1 market state rather than a full depth book
- Historical CSV input
- Simplified accepted/rejected order responses
- No exchange acknowledgement or fill lifecycle
- No persistence or recovery journal
- No authentication or encrypted transport
- Vector-based latency sample storage
- Linux/POSIX-specific networking and control-loop behavior

## Possible extensions

- Multi-symbol processing
- Full-depth order book
- Configurable accelerated replay
- Online percentile estimation
- Structured logging
- Exchange acknowledgements and fills
- Cancel and replace messages
- Persistent execution reports
- CPU affinity and thread pinning
- Lock-free event channels
- Criterion or Google Benchmark integration
- End-to-end socket-arrival-to-send latency measurement
- Automated disconnect and shutdown tests

## License

Add the license appropriate for your intended use.