#include "message_parser.h"
#include <chrono>
#include <iostream>

namespace trading {

uint32_t BinaryMessageParser::calculate_checksum(std::span<const char> data) {
    uint32_t checksum = 0;
    for (size_t i = 0; i < data.size(); ++i) {
        checksum ^= static_cast<uint32_t>(data[i]) << (i % 4 * 8);
    }
    return checksum;
}

bool BinaryMessageParser::validate_message(const MessageHeader& header, std::span<const char> payload) {
    uint32_t expected_checksum = calculate_checksum(payload);
    return header.checksum == expected_checksum;
}

MessageHeader BinaryMessageParser::parse_header(std::span<const char> data) {
    MessageHeader header{};
    if (data.size() >= sizeof(MessageHeader)) {
        std::memcpy(&header, data.data(), sizeof(MessageHeader));
    }
    return header;
}

std::expected<NewOrder, ParseError> BinaryMessageParser::parse_new_order(std::span<const char> data) {
    NewOrder order{};
    if (data.size() < sizeof(NewOrder)) {
        return std::unexpected(ParseError::InvalidLength);
    }
    std::memcpy(&order, data.data(), sizeof(NewOrder));
    if (order.side != 'B' && order.side != 'S') {
        return std::unexpected(ParseError::InvalidSide);
    }
    return order;
}

CancelOrder BinaryMessageParser::parse_cancel_order(std::span<const char> data) {
    CancelOrder order{};
    if (data.size() >= sizeof(CancelOrder)) {
        std::memcpy(&order, data.data(), sizeof(CancelOrder));
    }
    return order;
}

ModifyOrder BinaryMessageParser::parse_modify_order(std::span<const char> data) {
    ModifyOrder order{};
    if (data.size() >= sizeof(ModifyOrder)) {
        std::memcpy(&order, data.data(), sizeof(ModifyOrder));
    }
    return order;
}

size_t BinaryMessageParser::serialize_message(MessageType type, const void* payload,
                                       std::span<char> buffer) {
    MessageHeader header{};
    header.type = type;
    header.timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    size_t payload_size = 0;
    switch (type) {
        case MessageType::ORDER_ACK:
            payload_size = sizeof(OrderAck);
            break;
        case MessageType::TRADE:
            payload_size = sizeof(Trade);
            break;
        default:
            return 0;
    }

    header.length = sizeof(MessageHeader) + payload_size;

    if (buffer.size() < header.length) {
        return 0;
    }

    // Copy payload
    std::memcpy(buffer.data() + sizeof(MessageHeader), payload, payload_size);

    // Calculate and set checksum
    header.checksum = calculate_checksum(
        std::span<const char>(buffer.data() + sizeof(MessageHeader), payload_size));

    // Copy header once (with checksum)
    std::memcpy(buffer.data(), &header, sizeof(MessageHeader));

    return header.length;
}

size_t BinaryMessageParser::serialize_order_ack(const OrderAck& ack, std::span<char> buffer) {
    return serialize_message(MessageType::ORDER_ACK, &ack, buffer);
}

size_t BinaryMessageParser::serialize_trade(const Trade& trade, std::span<char> buffer) {
    return serialize_message(MessageType::TRADE, &trade, buffer);
}

std::expected<Order, ParseError> BinaryMessageParser::parse(std::span<const uint8_t> data) {
    #pragma pack(push, 1)
    struct WireNewOrder {
        uint8_t type;
        uint64_t order_id;
        uint64_t price;
        uint32_t quantity;
        char symbol[8];
        char side;
    };
    #pragma pack(pop)

    if (data.size() < sizeof(WireNewOrder)) {
        return std::unexpected(ParseError::InvalidLength);
    }

    const auto* msg = reinterpret_cast<const WireNewOrder*>(data.data());

    if (static_cast<MessageType>(msg->type) != MessageType::NEW_ORDER) {
        return std::unexpected(ParseError::InvalidType);
    }

    if (msg->side != 'B' && msg->side != 'S') {
        return std::unexpected(ParseError::InvalidSide);
    }

    std::string symbol_str(msg->symbol, strnlen(msg->symbol, 8));
    return Order(msg->order_id, msg->price, msg->quantity, symbol_str, msg->side == 'B');
}

} // namespace trading