#pragma once

#include "order_book.h"
#include "lockfree_queue/lockfree_queue.h"
#include "metrics_collector.h"
#include <unordered_map>
#include <thread>
#include <atomic>
#include <string>
#include <memory>
#include <expected>
#include <functional>

namespace trading {

/**
 * @brief Matching engine for processing and matching trading orders
 * 
 * The MatchingEngine manages multiple order books (one per trading symbol) and processes
 * orders in a lock-free queue. It runs a background worker thread that continuously processes
 * orders and generates trades when buy and sell orders match.
 */
class MatchingEngine {
public:
    /** @brief Result type for start operation */
    using StartResult = std::expected<void, std::string>;
    /** @brief Callback type for trade notifications */
    using OnTradeCallback = std::function<void(const Trade&)>;

    /**
     * @brief Construct a new Matching Engine object
     * 
     * @param metrics Optional metrics collector for performance monitoring
     */
    explicit MatchingEngine(IMetricsCollector* metrics = nullptr);
    
    /**
     * @brief Destroy the Matching Engine object
     */
    ~MatchingEngine();

    /**
     * @brief Start the matching engine worker thread
     * 
     * @return StartResult Empty on success, error message on failure
     */
    [[nodiscard]] StartResult start();
    
    /**
     * @brief Stop the matching engine and join the worker thread
     */
    void stop();
    
    /**
     * @brief Add an order to the processing queue
     * 
     * @param order The order to add
     */
    void add_order(const Order& order);
    
    /**
     * @brief Cancel an existing order
     * 
     * @param order_id The ID of the order to cancel
     * @return true if the order was cancelled, false if not found
     */
    [[nodiscard]] bool cancel_order(uint64_t order_id);
    
    /**
     * @brief Modify an existing order
     * 
     * @param order_id The ID of the order to modify
     * @param new_quantity The new quantity
     * @param new_price The new price
     * @return true if the order was modified, false if not found
     */
    [[nodiscard]] bool modify_order(uint64_t order_id, uint32_t new_quantity, uint64_t new_price);

    /**
     * @brief Set a callback to be notified of trades
     * 
     * @param callback The callback function
     */
    void set_trade_callback(OnTradeCallback callback);

private:
    /** @brief Worker thread function that processes orders from the queue */
    void process_orders();

    /** @brief Running flag for the worker thread */
    using AtomicBool = std::atomic<bool>;
    /** @brief Worker thread type */
    using WorkerThread = std::thread;
    /** @brief Lock-free queue for incoming orders */
    using OrderQueue = LockFreeQueue<Order, 16384>;
    /** @brief Trading symbol type */
    using Symbol = std::string;
    /** @brief Order book pointer type */
    using BookPtr = std::unique_ptr<OrderBook>;
    /** @brief Map of symbols to order books */
    using OrderBooks = std::unordered_map<Symbol, BookPtr>;
    /** @brief Map of order IDs to symbols */
    using OrderSymbolMap = std::unordered_map<uint64_t, Symbol>;

    /** @brief Flag indicating if the engine is running */
    AtomicBool m_running{false};
    /** @brief Background worker thread */
    WorkerThread m_worker_thread;
    /** @brief Queue for incoming orders */
    OrderQueue m_order_queue;
    /** @brief Order books for each symbol */
    OrderBooks m_order_books;
    /** @brief Mapping from order IDs to their symbols */
    OrderSymbolMap m_order_id_to_symbol;
    /** @brief Callback for trade notifications */
    OnTradeCallback m_trade_callback;
    /** @brief Metrics collector (optional) */
    IMetricsCollector* m_metrics;
};

}