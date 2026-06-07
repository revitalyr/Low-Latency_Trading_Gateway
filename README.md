# Low-Latency Trading Gateway

## Architecture

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Trading       │    │   Trading       │    │   Trading       │
│   Client 1      │    │   Client 2      │    │   Client N      │
└─────────┬───────┘    └─────────┬───────┘    └─────────┬───────┘
          │                      │                      │
          └──────────────────────┼──────────────────────┘
                                 │
                    ┌─────────────▼─────────────┐
                    │   Order Gateway (C++)     │
                    │   - TCP / TLS Server      │
                    │   - Binary Protocol       │
                    │   - Lock-free Queue       │
                    └─────────────┬─────────────┘
                                  │
                    ┌─────────────▼─────────────┐
                    │  Matching Engine (C++)    │
                    │  - Price-time priority    │
                    │  - Single-threaded worker │
                    │  - In-memory processing   │
                    └─────────────┬─────────────┘
                                  │
                    ┌─────────────▼─────────────┐
                    │   REST API (Rust)         │
                    │   - Actix-web             │
                    │   - PostgreSQL            │
                    │   - Redis Cache           │
                    │   - Prometheus Metrics    │
                    └───────────────────────────┘
```

## Technology Stack

### C++ Core (C++23)
- Matching Engine: Price-time priority order book
- Order Gateway: TCP/TLS server with custom binary protocol
- Network Layer: Select-based reactor, async send via outbox queue
- Concurrency: Lock-free MPSC ring buffer (sequence-numbered slots)
- TLS: OpenSSL 3.x with non-blocking handshake

### Rust API
- Web Framework: Actix-web for HTTP server
- Database: SQLx for PostgreSQL access
- Caching: Redis for data access
- Metrics: Prometheus for monitoring

### Infrastructure
- Database: PostgreSQL for persistent storage
- Cache: Redis for in-memory caching
- Containerization: Docker for deployment
- Monitoring: Prometheus metrics and health checks

## Project Structure

```
trading-platform/
├── cpp-core/
│   ├── matching_engine/     # Price-time priority matching
│   ├── order_gateway/       # TCP/TLS gateway and protocol
│   ├── lockfree_queue/      # Lock-free data structures
│   └── network/             # Network layer, TLS, message parsing
├── rust-api/
│   ├── src/
│   │   ├── main.rs         # Main application
│   │   ├── handlers.rs     # HTTP handlers
│   │   ├── models.rs       # Data models
│   │   ├── database.rs     # Database operations
│   │   └── metrics.rs      # Prometheus metrics
│   ├── Cargo.toml
│   └── Dockerfile
├── scripts/
│   └── init.sql            # Database schema
├── docker-compose.yml       # Development environment
└── README.md
```

## Building

### Prerequisites
- CMake 3.28+
- C++23 compiler (MSVC 2022+, GCC 13+, Clang 16+)
- OpenSSL 3.x (via vcpkg or system)
- vcpkg (recommended on Windows)

### Build (Windows with vcpkg)

```powershell
cmake -S cpp-core -B build `
  -DCMAKE_TOOLCHAIN_FILE=D:/work/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

### Build (Linux)

```bash
cmake -S cpp-core -B build
cmake --build build --config Release
```

### Build Tests

```bash
cmake -S cpp-core -B build -DBUILD_TESTS=ON
cmake --build build --config Release
./build/Release/trading_gateway_tests
```

## Usage

```bash
# Plain TCP
order_gateway 8080

# TLS
order_gateway 8080 --cert server.pem --key server.key
```

## Binary Protocol

| Offset | Size | Field |
|--------|------|-------|
| 0      | 1    | Message type |
| 1      | 8    | Payload length |
| 9      | 8    | Timestamp |
| 17     | 4    | Checksum (XOR-based) |
| 21     | N    | Payload |

Message types: `NEW_ORDER (1)`, `CANCEL_ORDER (2)`, `MODIFY_ORDER (3)`, `ORDER_ACK (4)`, `TRADE (5)`.

## Design Decisions

### Lock-free Communication
- MPSC ring buffer between gateway and matching engine
- No mutexes in hot path (CAS on producer side only)
- Sequence numbers per slot eliminate ABA problem

### Custom Binary Protocol
- Fixed-size headers, no variable-length encoding
- XOR-based checksum for integrity
- Bounds-checked parsing with `std::from_chars`

### C++ + Rust Combination
- C++ Core: Maximum performance for critical path
- Rust API: Memory safety with acceptable performance

## License

MIT License
