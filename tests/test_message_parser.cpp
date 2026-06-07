#include <boost/ut.hpp>
#include <vector>
#include <cstring>
#include <span>
#include <iostream>
#include "message_parser.h"
#include "message_types.h"

using namespace boost::ut;
using namespace trading;

suite message_parser_tests = [] {
    std::cout << "[SUITE] Message Parser Tests\n";
    "Parse valid NewOrder message"_test = [] {
        std::cout << "[TEST] Parse valid NewOrder message...\n";
        struct __pragma(pack(push, 1)) MockNewOrderMsg {
            uint8_t type;
            uint64_t order_id;
            uint64_t price;
            uint32_t quantity;
            char symbol[8];
            char side;
        };
        __pragma(pack(pop))
        auto raw_msg = MockNewOrderMsg();
        raw_msg.type = static_cast<uint8_t>(MessageType::NEW_ORDER);
        raw_msg.order_id = 12345;
        raw_msg.price = 50000;
        raw_msg.quantity = 100;
        std::strncpy(raw_msg.symbol, "BTCUSD", 6);
        raw_msg.side = 'B';
        auto buffer = std::vector<uint8_t>(sizeof(MockNewOrderMsg));
        std::memcpy(buffer.data(), &raw_msg, sizeof(MockNewOrderMsg));
        auto parser = BinaryMessageParser();
        auto result = parser.parse(std::span<const uint8_t>(buffer));
        expect(result.has_value());
        expect(result->id == 12345_u);
        expect(result->price == 50000_u);
        expect(result->quantity == 100_u);
        expect(std::string(result->symbol) == "BTCUSD");
        expect(result->is_buy);
    };

    "Reject invalid side"_test = [] {
        std::cout << "[TEST] Reject invalid side...\n";
        struct __pragma(pack(push, 1)) MockNewOrderMsg {
            uint8_t type;
            uint64_t order_id;
            uint64_t price;
            uint32_t quantity;
            char symbol[8];
            char side;
        };
        __pragma(pack(pop))
        auto raw_msg = MockNewOrderMsg();
        raw_msg.type = static_cast<uint8_t>(MessageType::NEW_ORDER);
        raw_msg.side = 'X';
        auto buffer = std::vector<uint8_t>(sizeof(MockNewOrderMsg));
        std::memcpy(buffer.data(), &raw_msg, sizeof(MockNewOrderMsg));
        auto parser = BinaryMessageParser();
        auto result = parser.parse(std::span<const uint8_t>(buffer));
        expect(not result.has_value());
    };

    "Handle incomplete message (fragmentation)"_test = [] {
        std::cout << "[TEST] Handle incomplete message (fragmentation)...\n";
        auto parser = BinaryMessageParser();
        auto partial_data = std::vector<uint8_t>({ static_cast<uint8_t>(MessageType::NEW_ORDER), 0x00 });
        auto result = parser.parse(std::span<const uint8_t>(partial_data));
        expect(not result.has_value());
    };

    "Reject non-NewOrder type"_test = [] {
        std::cout << "[TEST] Reject non-NewOrder type...\n";
        struct __pragma(pack(push, 1)) MockCancelMsg {
            uint8_t type;
            uint64_t order_id;
        };
        __pragma(pack(pop))
        auto raw_msg = MockCancelMsg();
        raw_msg.type = static_cast<uint8_t>(MessageType::CANCEL_ORDER);
        raw_msg.order_id = 1;
        auto buffer = std::vector<uint8_t>(sizeof(MockCancelMsg));
        std::memcpy(buffer.data(), &raw_msg, sizeof(MockCancelMsg));
        auto parser = BinaryMessageParser();
        auto result = parser.parse(std::span<const uint8_t>(buffer));
        expect(not result.has_value());
    };

    "Parse valid NewOrder with short symbol"_test = [] {
        std::cout << "[TEST] Parse valid NewOrder with short symbol...\n";
        struct __pragma(pack(push, 1)) MockNewOrderMsg {
            uint8_t type;
            uint64_t order_id;
            uint64_t price;
            uint32_t quantity;
            char symbol[8];
            char side;
        };
        __pragma(pack(pop))
        auto raw_msg = MockNewOrderMsg();
        raw_msg.type = static_cast<uint8_t>(MessageType::NEW_ORDER);
        raw_msg.order_id = 999;
        raw_msg.price = 12345;
        raw_msg.quantity = 50;
        std::strncpy(raw_msg.symbol, "ETH", 3);
        raw_msg.side = 'S';
        auto buffer = std::vector<uint8_t>(sizeof(MockNewOrderMsg));
        std::memcpy(buffer.data(), &raw_msg, sizeof(MockNewOrderMsg));
        auto parser = BinaryMessageParser();
        auto result = parser.parse(std::span<const uint8_t>(buffer));
        expect(result.has_value());
        expect(std::string(result->symbol) == "ETH");
        expect(not result->is_buy);
    };
};
