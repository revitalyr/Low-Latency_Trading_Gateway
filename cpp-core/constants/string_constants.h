#pragma once

#include <string>

#ifdef constant
#undef constant
#endif

// Empty string
#define STR_EMPTY ""

// Command line arguments
#define STR_ARG_CERT "--cert"
#define STR_ARG_KEY "--key"

// Error messages
#define STR_ERROR_INVALID_PORT "Invalid port: "
#define STR_ERROR_PORT_RANGE " (must be 1-65535)"
#define STR_ERROR_TLS_CERT "Failed to load TLS certificate/key"
#define STR_ERROR_FATAL "Fatal error: "
#define STR_ERROR_GENERIC "Error: "
#define STR_ERROR_INVALID_MESSAGE "Invalid message received"
#define STR_ERROR_INVALID_NEW_ORDER "Invalid new order message"
#define STR_ERROR_UNKNOWN_MESSAGE_TYPE "Unknown message type: "
#define STR_ERROR_CERT_LOAD "Failed to load certificate: "
#define STR_ERROR_KEY_LOAD "Failed to load private key: "
#define STR_ERROR_START_MATCHING_ENGINE "Failed to start matching engine: "
#define STR_ERROR_START_TCP_SERVER "Failed to start TCP server: "
#define STR_ERROR_PROCESSING_ORDER "Error processing order: "
#define STR_ERROR_CANCELLING_ORDER "Error cancelling order: "
#define STR_ERROR_MODIFYING_ORDER "Error modifying order: "
#define STR_ERROR_CANCEL_REJECTED "Cancel request rejected (queue full)"
#define STR_ERROR_MODIFY_REJECTED "Modify request rejected (queue full)"
#define STR_ERROR_ORDER_QUEUE_FULL "Order queue full!"

// Success messages
#define STR_MSG_STARTING_GATEWAY "Starting Trading Gateway on port "
#define STR_MSG_TLS_ENABLED "TLS enabled (cert="
#define STR_MSG_SERVER_RUNNING "Server running. Press Ctrl+C to stop."
#define STR_MSG_SERVER_STOPPED "Server stopped gracefully"
#define STR_MSG_GATEWAY_STARTED "Gateway server started successfully"
#define STR_MSG_GATEWAY_STOPPED "Gateway server stopped"

// Order processing messages
#define STR_MSG_NEW_ORDER_PROCESSED "New order processed: "
#define STR_MSG_CANCEL_ORDER_PROCESSED "Cancel order processed: "
#define STR_MSG_MODIFY_ORDER_PROCESSED "Modify order processed: "
#define STR_MSG_ORDER_SUCCESS " - Success"
#define STR_MSG_ORDER_FAILED " - Failed"
#define STR_MSG_BUY " BUY"
#define STR_MSG_SELL " SELL"

// Session management
#define STR_SESSION_PREFIX "session_"
#define STR_MSG_CLIENT_REGISTERED "Client registered: "
#define STR_MSG_CLIENT_UNREGISTERED "Client unregistered: "
#define STR_MSG_CLIENT_CONNECTED "Client connected (fd="

// Trading symbols
#define STR_SYMBOL_BTCUSD "BTCUSD"
#define STR_SYMBOL_ETHUSD "ETHUSD"
#define STR_SYMBOL_ETH "ETH"

// Order sides
#define STR_SIDE_BUY 'B'
#define STR_SIDE_SELL 'S'
#define STR_SIDE_INVALID 'X'

// Test messages
#define STR_TEST_QUEUE_CONSTRUCTION "[TEST] Queue construction and empty check..."
#define STR_TEST_SIMPLE_ENQUEUE_DEQUEUE "[TEST] Simple Enqueue Dequeue..."
#define STR_TEST_FIFO_ORDERING "[TEST] FIFO Ordering..."
#define STR_TEST_QUEUE_FULL "[TEST] Queue full scenario..."
#define STR_TEST_MULTI_PRODUCER_CONSUMER "[TEST] Multi-producer/Consumer Stress Test..."
#define STR_TEST_SUITE_MESSAGE_PARSER "[SUITE] Message Parser Tests"
#define STR_TEST_PARSE_VALID_NEW_ORDER "[TEST] Parse valid NewOrder message..."
#define STR_TEST_REJECT_INVALID_SIDE "[TEST] Reject invalid side..."
#define STR_TEST_HANDLE_INCOMPLETE "[TEST] Handle incomplete message (fragmentation)..."
#define STR_TEST_REJECT_NON_NEW_ORDER "[TEST] Reject non-NewOrder type..."
#define STR_TEST_PARSE_SHORT_SYMBOL "[TEST] Parse valid NewOrder with short symbol..."
#define STR_TEST_SUITE_MATCHING_ENGINE "[SUITE] Matching Engine Tests"
#define STR_TEST_ORDERBOOK_BASIC "[TEST] OrderBook basic operations..."
#define STR_TEST_SIMPLE_BUY_SELL "[TEST] Simple buy/sell match..."
#define STR_TEST_PARTIAL_FILL "[TEST] Partial fill test..."
#define STR_TEST_NO_MATCH "[TEST] No match scenario..."
#define STR_TEST_CANCEL_ORDER "[TEST] Cancel order test..."
#define STR_TEST_MODIFY_ORDER "[TEST] Modify order test..."
#define STR_TEST_MULTIPLE_SYMBOLS "[TEST] Multiple symbols isolation test..."
#define STR_TEST_MATCHING_ENGINE_INTEGRATION "[TEST] MatchingEngine integration test..."
#define STR_TEST_SUITE_PERFORMANCE "[SUITE] Performance Tests"
#define STR_TEST_BENCHMARK_PLACEHOLDER "[TEST] Benchmark placeholder (skipped)..."
#define STR_TEST_SUITE_TCP_SERVER "[SUITE] TCP Server Tests"
#define STR_TEST_SERVER_START_ACCEPT "[TEST] Server start and accept connection..."
#define STR_TEST_SUITE_GATEWAY_SERVER "[SUITE] Gateway Server Tests"
#define STR_TEST_GATEWAY_ACCEPTS_CONNECTION "[TEST] GatewayServer accepts connection and processes order..."
#define STR_TEST_GATEWAY_MULTIPLE_CLIENTS "[TEST] GatewayServer multiple clients..."

// Test suite header/footer
#define STR_TEST_SUITE_HEADER "========================================\n  Trading Gateway Test Suite\n========================================"
#define STR_TEST_SUITE_FOOTER "========================================\n  Test Suite Completed\n========================================"

// TCP server messages
#define STR_MSG_TCP_STARTED "TCP Server started on port "
#define STR_MSG_BOOST_ASIO " (Boost.Asio)"
#define STR_MSG_TLS_HANDSHAKE_COMPLETE "TLS handshake complete (fd="
#define STR_MSG_TLS_HANDSHAKE_FAILED "TLS handshake failed (fd="
#define STR_MSG_READ_ERROR "Read error (fd="
#define STR_MSG_WRITE_ERROR "Write error (fd="
#define STR_MSG_SOCKET_ERROR "Socket error: "
