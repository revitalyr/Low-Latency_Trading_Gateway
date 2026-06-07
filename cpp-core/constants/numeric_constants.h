#pragma once

#include <cstdint>

namespace trading::defs {

// Network constants
constexpr uint16_t DEFAULT_GATEWAY_PORT = 8080;
constexpr uint16_t STATS_D_PORT = 8125;
constexpr const char* STATS_D_HOST = "127.0.0.1";

// TCP server constants
constexpr int TCP_BACKLOG = 128;
constexpr size_t TCP_BUFFER_SIZE = 4096;

// Port validation
constexpr uint16_t MIN_PORT = 1;
constexpr uint16_t MAX_PORT = 65535;

// Session ID generation
constexpr int SESSION_ID_MIN = 100000;
constexpr int SESSION_ID_MAX = 999999;

// Timing constants (milliseconds)
constexpr int SERVER_SHUTDOWN_CHECK_INTERVAL_MS = 100;
constexpr int STATS_D_FLUSH_INTERVAL_MS = 10;

// Test ports
constexpr uint16_t TEST_GATEWAY_PORT_1 = 9090;
constexpr uint16_t TEST_GATEWAY_PORT_2 = 9091;
constexpr uint16_t TEST_TCP_PORT = 8080;

// Lock-free queue test constants
constexpr int LOCKFREE_QUEUE_SIZE = 1024;
constexpr int LOCKFREE_QUEUE_TEST_SIZE = 16;
constexpr int LOCKFREE_QUEUE_SMALL_SIZE = 4;
constexpr int NUM_PRODUCERS = 4;
constexpr int ITEMS_PER_PRODUCER = 1000;

// Order test constants
constexpr uint64_t TEST_ORDER_ID_1 = 1;
constexpr uint64_t TEST_ORDER_ID_2 = 2;
constexpr uint64_t TEST_ORDER_ID_3 = 3;
constexpr uint64_t TEST_ORDER_ID_1001 = 1001;
constexpr uint64_t TEST_PRICE_50000 = 50000;
constexpr uint64_t TEST_PRICE_50001 = 50001;
constexpr uint64_t TEST_PRICE_49999 = 49999;
constexpr uint32_t TEST_QUANTITY_10 = 10;
constexpr uint32_t TEST_QUANTITY_5 = 5;
constexpr uint32_t TEST_QUANTITY_15 = 15;
constexpr uint32_t TEST_QUANTITY_50 = 50;
constexpr uint32_t TEST_QUANTITY_100 = 100;
constexpr uint32_t TEST_QUANTITY_12345 = 12345;

// Message parser test constants
constexpr uint64_t TEST_PARSER_ORDER_ID_12345 = 12345;
constexpr uint64_t TEST_PARSER_ORDER_ID_999 = 999;
constexpr uint64_t TEST_PARSER_PRICE_50000 = 50000;
constexpr uint64_t TEST_PARSER_PRICE_12345 = 12345;

// Matching engine test constants
constexpr int TRADE_PROCESSING_TIMEOUT_MS = 500;
constexpr int TRADE_PROCESSING_MAX_ATTEMPTS = 50;
constexpr int TRADE_PROCESSING_SLEEP_MS = 10;

// Gateway server test constants
constexpr int GATEWAY_CLIENT_SLEEP_MS = 100;

// Message header sizes
constexpr size_t MESSAGE_HEADER_SIZE = sizeof(uint8_t) + sizeof(uint64_t) + sizeof(uint64_t) + sizeof(uint32_t);

// Symbol sizes
constexpr size_t SYMBOL_SIZE = 8;
constexpr size_t REASON_SIZE = 64;

} // namespace trading::defs
