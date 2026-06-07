#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <expected>

namespace trading {

/**
 * @brief Message type enumeration for trading protocol
 */
enum class MessageType : uint8_t {
    /** @brief New order message */
    NEW_ORDER = 1,
    /** @brief Cancel order message */
    CANCEL_ORDER = 2,
    /** @brief Modify order message */
    MODIFY_ORDER = 3,
    /** @brief Order acknowledgment message */
    ORDER_ACK = 4,
    /** @brief Trade notification message */
    TRADE = 5
};

#pragma pack(push, 1)

/**
 * @brief Message header structure
 */
struct MessageHeader {
    MessageType type;      /**< Message type */
    uint64_t length;       /**< Message length in bytes */
    uint64_t timestamp;    /**< Message timestamp */
    uint32_t checksum;     /**< Message checksum for validation */
};

/**
 * @brief New order message structure
 */
struct NewOrder {
    uint64_t order_id;     /**< Unique order identifier */
    uint64_t price;        /**< Order price */
    uint32_t quantity;     /**< Order quantity */
    char symbol[8];        /**< Trading symbol (null-terminated) */
    char side;             /**< Order side ('B' for buy, 'S' for sell) */
};

/**
 * @brief Cancel order message structure
 */
struct CancelOrder {
    uint64_t order_id;     /**< Order ID to cancel */
};

/**
 * @brief Modify order message structure
 */
struct ModifyOrder {
    uint64_t order_id;     /**< Order ID to modify */
    uint64_t new_price;    /**< New price */
    uint32_t new_quantity; /**< New quantity */
};

/**
 * @brief Order acknowledgment message structure
 */
struct OrderAck {
    uint64_t order_id;     /**< Order ID being acknowledged */
    bool accepted;         /**< Whether the order was accepted */
    uint64_t timestamp;    /**< Acknowledgment timestamp */
    char reason[64];       /**< Rejection reason (if not accepted) */
};

#pragma pack(pop)

/**
 * @brief Order command enumeration
 */
enum class OrderCommand : uint8_t {
    ADD,     /**< Add order command */
    CANCEL,  /**< Cancel order command */
    MODIFY   /**< Modify order command */
};

/**
 * @brief Order structure used internally by the matching engine
 */
struct Order {
    uint64_t id;           /**< Order ID */
    uint64_t price;        /**< Order price */
    uint64_t quantity;     /**< Order quantity */
    char symbol[8];        /**< Trading symbol */
    bool is_buy;           /**< True if buy order, false if sell */
    uint64_t timestamp;    /**< Order timestamp */
    OrderCommand command;  /**< Order command type */

    Order() : command(OrderCommand::ADD) {}
    Order(uint64_t id_, uint64_t price_, uint64_t qty_, const std::string& sym_, bool buy_)
        : id(id_), price(price_), quantity(qty_), is_buy(buy_), timestamp(0), command(OrderCommand::ADD) {
        std::memset(symbol, 0, sizeof(symbol));
        std::strncpy(symbol, sym_.c_str(), sizeof(symbol));
    }
};

/**
 * @brief Trade structure representing a matched trade
 */
struct Trade {
    uint64_t buy_order_id;   /**< Buy order ID */
    uint64_t sell_order_id;  /**< Sell order ID */
    uint64_t price;          /**< Trade price */
    uint64_t quantity;       /**< Trade quantity */
    char symbol[8];          /**< Trading symbol */
    uint64_t timestamp;      /**< Trade timestamp */

    Trade() = default;
    Trade(uint64_t b_id, uint64_t s_id, uint64_t p, uint64_t q, const std::string& sym)
        : buy_order_id(b_id), sell_order_id(s_id), price(p), quantity(q), timestamp(0) {
        std::memset(symbol, 0, sizeof(symbol));
        std::strncpy(symbol, sym.c_str(), sizeof(symbol));
    }
};

/**
 * @brief Parse error enumeration
 */
enum class ParseError { InvalidLength, InvalidType, InvalidSide, Unknown };

/**
 * @brief Queue error enumeration
 */
enum class QueueError { Full, Empty };

} // namespace trading
