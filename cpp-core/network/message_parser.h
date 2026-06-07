#pragma once
#include "imessage_parser.h"

namespace trading {

/**
 * @brief Binary message parser for trading protocol messages
 * 
 * The BinaryMessageParser implements the IMessageParser interface for parsing
 * and serializing binary trading protocol messages including orders, acknowledgments,
 * and trades. It supports checksum validation for message integrity.
 */
class BinaryMessageParser : public IMessageParser {
public:
    /**
     * @brief Calculate checksum for data validation
     * 
     * @param data The data to calculate checksum for
     * @return uint32_t The calculated checksum
     */
    [[nodiscard]] static uint32_t calculate_checksum(std::span<const char> data);

    /**
     * @brief Parse message header from binary data
     * 
     * @param data The binary data containing the header
     * @return MessageHeader The parsed message header
     */
    [[nodiscard]] MessageHeader parse_header(std::span<const char> data) override;
    
    /**
     * @brief Validate message integrity using checksum
     * 
     * @param header The message header
     * @param payload The message payload
     * @return true if message is valid, false otherwise
     */
    [[nodiscard]] bool validate_message(const MessageHeader& header, std::span<const char> payload) override;
    
    /**
     * @brief Parse a NewOrder message from binary data
     * 
     * @param data The binary data containing the NewOrder message
     * @return std::expected<NewOrder, ParseError> The parsed order or error
     */
    [[nodiscard]] std::expected<NewOrder, ParseError> parse_new_order(std::span<const char> data) override;
    
    /**
     * @brief Parse a CancelOrder message from binary data
     * 
     * @param data The binary data containing the CancelOrder message
     * @return CancelOrder The parsed cancel order
     */
    [[nodiscard]] CancelOrder parse_cancel_order(std::span<const char> data) override;
    
    /**
     * @brief Parse a ModifyOrder message from binary data
     * 
     * @param data The binary data containing the ModifyOrder message
     * @return ModifyOrder The parsed modify order
     */
    [[nodiscard]] ModifyOrder parse_modify_order(std::span<const char> data) override;
    
    /**
     * @brief Serialize an OrderAck message to binary format
     * 
     * @param ack The order acknowledgment to serialize
     * @param buffer The buffer to write the serialized data to
     * @return size_t Number of bytes written
     */
    [[nodiscard]] size_t serialize_order_ack(const OrderAck& ack, std::span<char> buffer) override;
    
    /**
     * @brief Serialize a Trade message to binary format
     * 
     * @param trade The trade to serialize
     * @param buffer The buffer to write the serialized data to
     * @return size_t Number of bytes written
     */
    [[nodiscard]] size_t serialize_trade(const Trade& trade, std::span<char> buffer) override;
    
    /**
     * @brief Parse a generic order message from binary data
     * 
     * @param data The binary data containing the order message
     * @return std::expected<Order, ParseError> The parsed order or error
     */
    [[nodiscard]] std::expected<Order, ParseError> parse(std::span<const uint8_t> data) override;

private:
    /**
     * @brief Serialize a message to binary format
     * 
     * @param type The message type
     * @param payload Pointer to the payload data
     * @param buffer The buffer to write the serialized data to
     * @return size_t Number of bytes written
     */
    [[nodiscard]] size_t serialize_message(MessageType type, const void* payload, std::span<char> buffer);
};

} // namespace trading
