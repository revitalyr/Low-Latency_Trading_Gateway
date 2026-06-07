#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <string>
#include <cstdint>
#include <thread>
#include <atomic>
#include <mutex>
#include <deque>
#include <span>

#include <boost/asio.hpp>

#include "metrics_collector.h"
#include "thread_safety.h"

namespace trading {

/**
 * @brief StatsD client for sending metrics to a StatsD server
 * 
 * The StatsDClient implements the IMetricsCollector interface to send timing and
 * counter metrics to a StatsD server over UDP. It uses a background thread to flush
 * metrics in batches for efficiency.
 */
class StatsDClient : public IMetricsCollector {
public:
    /** @brief Host address type */
    using Host = std::string;
    /** @brief Port number type */
    using Port = uint16_t;
    /** @brief Metric key type */
    using Key = std::string;

    /**
     * @brief Construct a new StatsD Client object
     * 
     * @param host The StatsD server host address
     * @param port The StatsD server port
     */
    StatsDClient(const Host& host, Port port);
    
    /**
     * @brief Destroy the StatsD Client object
     */
    ~StatsDClient();

    /**
     * @brief Record a timing metric
     * 
     * @param key The metric key
     * @param value The timing value in milliseconds
     */
    void timing(const Key& key, uint64_t value) override;
    
    /**
     * @brief Increment a counter metric
     * 
     * @param key The metric key
     */
    void increment(const Key& key) override;

private:
    /** @brief Background thread function that flushes metrics */
    void flush_loop();
    
    /** @brief Send raw data to the StatsD server */
    void send_raw(std::span<const char> data);

    /** @brief StatsD server host */
    Host m_host;
    /** @brief StatsD server port */
    Port m_port;

    /** @brief Boost.Asio IO context */
    boost::asio::io_context m_io_ctx;
    /** @brief UDP socket */
    boost::asio::ip::udp::socket m_sock;
    /** @brief UDP endpoint */
    boost::asio::ip::udp::endpoint m_dest;

    /** @brief Background flush thread */
    std::thread m_flush_thread;
    /** @brief Running flag */
    std::atomic<bool> m_running{false};
    /** @brief Mutex for queue protection */
    std::mutex m_mutex;
    /** @brief Queue of metrics to send */
    std::deque<std::string> m_queue TS_GUARDED_BY(m_mutex);
};

} // namespace trading
