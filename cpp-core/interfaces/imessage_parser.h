#pragma once
#include <optional>
#include <cstddef>
#include <cstdint>
#include <span>
#include <expected>
#include "message_types.h"

namespace trading {

/**
 * @brief Interface for message parsers
 * 
 * The IMessageParser interface defines the contract for parsing and serializing
 * trading protocol messages. Implementations can support different message formats
 * (e.g., binary, JSON, protobuf).
 */
class IMessageParser {
public:
    virtual ~IMessageParser() = default;

    /**
     * @brief Parse message header from data
     * 
     * @param data The data containing the message header
     * @return MessageHeader The parsed message header
     */
    [[nodiscard]] virtual MessageHeader parse_header(std::span<const char> data) = 0;
    
    /**
     * @brief Validate message integrity
     * 
     * @param header The message header
     * @param payload The message payload
     * @return true if valid, false otherwise
     */
    [[nodiscard]] virtual bool validate_message(const MessageHeader& header, std::span<const char> payload) = 0;
    
    /**
     * @brief Parse a NewOrder message
     * 
     * @param data The data containing the NewOrder message
     * @return std::expected<NewOrder, ParseError> The parsed order or error
     */
    [[nodiscard]] virtual std::expected<NewOrder, ParseError> parse_new_order(std::span<const char> data) = 0;
    
    /**
     * @brief Parse a CancelOrder message
     * 
     * @param data The data containing the CancelOrder message
     * @return CancelOrder The parsed cancel order
     */
    [[nodiscard]] virtual CancelOrder parse_cancel_order(std::span<const char> data) = 0;
    
    /**
     * @brief Parse a ModifyOrder message
     * 
     * @param data The data containing the ModifyOrder message
     * @return ModifyOrder The parsed modify order
     */
    [[nodiscard]] virtual ModifyOrder parse_modify_order(std::span<const char> data) = 0;
    
    /**
     * @brief Serialize an OrderAck message
     * 
     * @param ack The order acknowledgment to serialize
     * @param buffer The buffer to write to
     * @return size_t Number of bytes written
     */
    [[nodiscard]] virtual size_t serialize_order_ack(const OrderAck& ack, std::span<char> buffer) = 0;
    
    /**
     * @brief Serialize a Trade message
     * 
     * @param trade The trade to serialize
     * @param buffer The buffer to write to
     * @return size_t Number of bytes written
     */
    [[nodiscard]] virtual size_t serialize_trade(const Trade& trade, std::span<char> buffer) = 0;
    
    /**
     * @brief Parse a generic order message
     * 
     * @param data The data containing the order message
     * @return std::expected<Order, ParseError> The parsed order or error
     */
    [[nodiscard]] virtual std::expected<Order, ParseError> parse(std::span<const uint8_t> data) = 0;
};

} // namespace trading
