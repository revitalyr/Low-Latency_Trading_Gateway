#pragma once

#include <cstdint>
#include <memory>
#include <atomic>
#include <span>
#include "network/tcp_server.h"
#include <boost/asio/ssl.hpp>
#include <mutex>
#include <unordered_map>
#include "matching_engine/matching_engine.h"
#include "network/message_parser.h"
#include "network/statsd_client.h"
#include "imessage_parser.h"
#include "thread_safety.h"
#include <expected>
#include <string>

namespace trading {

/**
 * @brief Trading gateway server that integrates TCP server and matching engine
 * 
 * The GatewayServer provides a complete trading gateway that accepts client connections,
 * parses trading messages, routes orders to the matching engine, and sends back
 * acknowledgments and trade notifications. It supports TLS encryption and session management.
 */
class GatewayServer {
public:
    /** @brief Port number type */
    using Port = uint16_t;
    /** @brief Result type for start operation */
    using StartResult = std::expected<void, std::string>;
    
    /**
     * @brief Construct a new Gateway Server object
     * 
     * @param port The port number to listen on
     * @param parser Optional custom message parser (uses BinaryMessageParser if null)
     */
    explicit GatewayServer(Port port, IMessageParser* parser = nullptr);
    
    /**
     * @brief Destroy the Gateway Server object
     */
    ~GatewayServer();

    /**
     * @brief Start the gateway server
     * 
     * @return StartResult Empty on success, error message on failure
     */
    [[nodiscard]] StartResult start();
    
    /**
     * @brief Stop the gateway server
     */
    void stop();
    
    /**
     * @brief Check if the server is running
     * 
     * @return true if running, false otherwise
     */
    bool is_running() const { return m_running; }

    /**
     * @brief Load TLS certificate and private key
     * 
     * @param cert_path Path to the certificate file
     * @param key_path Path to the private key file
     * @return true if loaded successfully, false otherwise
     */
    [[nodiscard]] bool load_tls_certificate(const std::string& cert_path, const std::string& key_path);

private:
    /**
     * @brief Handle a new order message
     * 
     * @param client_fd The client file descriptor
     * @param order The new order to process
     */
    void handle_new_order(int client_fd, const NewOrder& order);
    
    /**
     * @brief Handle a cancel order message
     * 
     * @param client_fd The client file descriptor
     * @param order The cancel order to process
     */
    void handle_cancel_order(int client_fd, const CancelOrder& order);
    
    /**
     * @brief Handle a modify order message
     * 
     * @param client_fd The client file descriptor
     * @param order The modify order to process
     */
    void handle_modify_order(int client_fd, const ModifyOrder& order);

    /**
     * @brief Send an order acknowledgment to a client
     * 
     * @param client_fd The client file descriptor
     * @param order_id The order ID
     * @param accepted Whether the order was accepted
     * @param reason The reason for rejection (if any)
     */
    void send_order_ack(int client_fd, uint64_t order_id, bool accepted, const std::string& reason);
    
    /**
     * @brief Send a trade notification to a client
     * 
     * @param client_fd The client file descriptor
     * @param trade The trade to notify about
     */
    void send_trade_notification(int client_fd, const Trade& trade);

    /**
     * @brief Generate a unique session ID
     * 
     * @return std::string The generated session ID
     */
    std::string generate_session_id();
    
    /**
     * @brief Register a new client session
     * 
     * @param client_fd The client file descriptor
     */
    void register_client(int client_fd);
    
    /**
     * @brief Unregister a client session
     * 
     * @param client_fd The client file descriptor
     */
    void unregister_client(int client_fd);

    /** @brief Atomic boolean type */
    using AtomicBool = std::atomic<bool>;
    /** @brief TCP server pointer type */
    using TcpServerPtr = std::shared_ptr<TCPServer>;
    /** @brief Matching engine pointer type */
    using EnginePtr = std::unique_ptr<MatchingEngine>;
    /** @brief Client sessions map type */
    using ClientSessions = std::unordered_map<int, std::string>;
    /** @brief Order to client map type */
    using OrderMap = std::unordered_map<uint64_t, int>;
    /** @brief Mutex type */
    using Mutex = std::mutex;

    /** @brief Port number */
    Port m_port;
    /** @brief Running flag */
    AtomicBool m_running{false};
    /** @brief StatsD metrics client */
    StatsDClient m_statsd;
    /** @brief Default binary message parser */
    BinaryMessageParser m_default_parser;
    /** @brief Message parser (may be custom) */
    IMessageParser* m_parser;
    /** @brief SSL context for TLS */
    boost::asio::ssl::context m_ssl_ctx;
    /** @brief Flag indicating if TLS is enabled */
    bool m_use_tls = false;

    /** @brief TCP server instance */
    TcpServerPtr m_tcp_server;
    /** @brief Matching engine instance */
    EnginePtr m_matching_engine;

    /** @brief Mutex for session management */
    Mutex m_session_mutex;
    /** @brief Map of client FDs to session IDs */
    ClientSessions m_client_sessions TS_GUARDED_BY(m_session_mutex);
    /** @brief Map of order IDs to client FDs */
    OrderMap m_order_to_client TS_GUARDED_BY(m_session_mutex);
};

}