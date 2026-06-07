#include "matching_engine.h"
#include <iostream>
#include <thread>
#include <chrono>

#if defined(_MSC_VER)
    #include <intrin.h>
#else
    #include <immintrin.h>
#endif

namespace trading {

MatchingEngine::MatchingEngine(IMetricsCollector* metrics) : m_running(false), m_metrics(metrics) {
}

MatchingEngine::~MatchingEngine() {
    stop();
}

MatchingEngine::StartResult MatchingEngine::start() {
    // Use compare_exchange to ensure thread-safe state transition
    bool expected = false;
    if (!m_running.compare_exchange_strong(expected, true)) {
        return std::unexpected("MatchingEngine already started");
    }
    m_worker_thread = std::thread(&MatchingEngine::process_orders, this);
    return {};
}

void MatchingEngine::stop() {
    m_running.store(false);
    if (m_worker_thread.joinable()) {
        m_worker_thread.join();
    }
}

void MatchingEngine::add_order(const Order& order) {
    auto result = m_order_queue.push(order);
    if (!result) {
        std::cerr << "Order queue full!" << std::endl;
    }
}

bool MatchingEngine::cancel_order(uint64_t order_id) {
    Order cmd;
    cmd.id = order_id;
    cmd.command = OrderCommand::CANCEL;
    return m_order_queue.push(cmd).has_value();
}

bool MatchingEngine::modify_order(uint64_t order_id, uint32_t new_quantity, uint64_t new_price) {
    Order cmd;
    cmd.id = order_id;
    cmd.quantity = new_quantity;
    cmd.price = new_price;
    cmd.command = OrderCommand::MODIFY;
    return m_order_queue.push(cmd).has_value();
}

void MatchingEngine::set_trade_callback(OnTradeCallback callback) {
    m_trade_callback = std::move(callback);
}

void MatchingEngine::process_orders() {
    while (m_running.load(std::memory_order_relaxed)) {
        auto result = m_order_queue.pop();
        if (!result) {
            std::this_thread::yield();
            continue;
        }

        Order& order = *result;
        auto start_time = std::chrono::steady_clock::now();

        if (order.command == OrderCommand::ADD) {
            Symbol symbol(order.symbol);
            m_order_id_to_symbol[order.id] = symbol;

            auto& book = m_order_books[symbol];
            if (!book) {
                book = std::make_unique<OrderBook>(symbol);
            }

            auto trades = book->add_order(order);
            if (m_trade_callback) {
                for (const auto& trade : trades) {
                    m_trade_callback(trade);
                }
            }
        }
        else if (order.command == OrderCommand::CANCEL) {
            if (auto it = m_order_id_to_symbol.find(order.id); it != m_order_id_to_symbol.end()) {
                if (auto book_it = m_order_books.find(it->second); book_it != m_order_books.end()) {
                    (void)book_it->second->cancel_order(order.id);
                }
                m_order_id_to_symbol.erase(it);
            }
        }
        else if (order.command == OrderCommand::MODIFY) {
            if (auto it = m_order_id_to_symbol.find(order.id); it != m_order_id_to_symbol.end()) {
                if (auto book_it = m_order_books.find(it->second); book_it != m_order_books.end()) {
                    (void)book_it->second->modify_order(order.id, static_cast<uint32_t>(order.quantity), order.price);
                }
            }
        }

        auto end_time = std::chrono::steady_clock::now();
        auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();

        if (m_metrics) {
            m_metrics->timing("engine.process_latency_us", duration_us);
            m_metrics->increment("engine.orders_processed");
        }
    }
}

}