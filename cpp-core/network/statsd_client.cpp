#include "statsd_client.h"
#include "constants/numeric_constants.h"
#include <iostream>
#include <chrono>
#include <thread>

namespace trading {
using namespace trading::defs;

StatsDClient::StatsDClient(const Host& host, Port port)
    : m_host(host), m_port(port), m_sock(m_io_ctx) {

    boost::system::error_code ec;

    m_sock.open(boost::asio::ip::udp::v4(), ec);
    if (ec) {
        std::cerr << "StatsDClient: failed to create UDP socket: "
                  << ec.message() << std::endl;
        return;
    }

    m_dest = boost::asio::ip::udp::endpoint(
        boost::asio::ip::make_address(m_host, ec), m_port);

    m_running.store(true);
    m_flush_thread = std::thread(&StatsDClient::flush_loop, this);
}

StatsDClient::~StatsDClient() {
    m_running.store(false);
    if (m_flush_thread.joinable()) {
        m_flush_thread.join();
    }
}

void StatsDClient::timing(const Key& key, uint64_t value) {
    std::string msg = key + ":" + std::to_string(value) + "|ms";
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_queue.push_back(std::move(msg));
    }
}

void StatsDClient::increment(const Key& key) {
    std::string msg = key + ":1|c";
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_queue.push_back(std::move(msg));
    }
}

void StatsDClient::flush_loop() {
    while (m_running.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(STATS_D_FLUSH_INTERVAL_MS));

        std::deque<std::string> batch;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            batch.swap(m_queue);
        }

        for (const auto& msg : batch) {
            boost::system::error_code ec;
            m_sock.send_to(boost::asio::buffer(msg.data(), msg.size()),
                           m_dest, 0, ec);
            if (ec) {
                std::cerr << "StatsD send error: " << ec.message() << std::endl;
            }
        }
    }
}

} // namespace trading
