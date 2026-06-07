#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601  // Windows 7+
#endif

#include <functional>
#include <atomic>
#include <memory>
#include <thread>
#include <mutex>
#include <cstdint>
#include <expected>
#include <string>
#include <vector>
#include <deque>
#include <span>
#include <unordered_map>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include "thread_safety.h"

namespace trading {

/**
 * @brief Asynchronous TCP server with optional TLS support
 * 
 * The TCPServer provides a high-performance asynchronous TCP server using Boost.Asio.
 * It supports TLS encryption, custom message handlers, and manages multiple client sessions.
 * The server runs on a dedicated reactor thread for optimal performance.
 */
class TCPServer : public std::enable_shared_from_this<TCPServer> {
public:
    /** @brief Port number type */
    using Port = uint16_t;
    /** @brief Result type for start operation */
    using StartResult = std::expected<void, std::string>;
    /** @brief Socket file descriptor type */
    using SocketFd = int;

    /** @brief Handler for incoming messages */
    using MessageHandler = std::function<size_t(SocketFd, std::span<const char>)>;
    /** @brief Handler for new client connections */
    using ConnectHandler = std::function<void(SocketFd)>;
    /** @brief Handler for client disconnections */
    using DisconnectHandler = std::function<void(SocketFd)>;

    /**
     * @brief Construct a new TCP Server object
     * 
     * @param port The port number to listen on
     */
    explicit TCPServer(Port port);
    
    /**
     * @brief Destroy the TCP Server object
     */
    ~TCPServer();

    /**
     * @brief Start the TCP server
     * 
     * @return StartResult Empty on success, error message on failure
     */
    [[nodiscard]] StartResult start();
    
    /**
     * @brief Stop the TCP server and close all connections
     */
    void stop();

    /**
     * @brief Set the handler for incoming messages
     * 
     * @param h The message handler function
     */
    void set_message_handler(MessageHandler h);
    
    /**
     * @brief Set the handler for new client connections
     * 
     * @param h The connect handler function
     */
    void set_connect_handler(ConnectHandler h);
    
    /**
     * @brief Set the handler for client disconnections
     * 
     * @param h The disconnect handler function
     */
    void set_disconnect_handler(DisconnectHandler h);

    /**
     * @brief Set the TLS context for encrypted connections
     * 
     * @param ctx The SSL context to use
     */
    void set_tls_context(boost::asio::ssl::context* ctx);

    /**
     * @brief Send data to a specific client
     * 
     * @param fd The socket file descriptor of the client
     * @param data The data to send
     */
    void send(SocketFd fd, std::span<const char> data);

private:
    /**
     * @brief Internal class representing a client session
     */
    class Session : public std::enable_shared_from_this<Session> {
    public:
        /**
         * @brief Construct a new Session object
         * 
         * @param sock The TCP socket
         * @param ssl_ctx Optional SSL context for TLS
         * @param fd The socket file descriptor
         */
        Session(boost::asio::ip::tcp::socket sock,
                boost::asio::ssl::context* ssl_ctx,
                SocketFd fd);
        
        /**
         * @brief Destroy the Session object
         */
        ~Session();

        /**
         * @brief Start the session with message and disconnect handlers
         * 
         * @param on_msg Handler for incoming messages
         * @param on_disc Handler for disconnections
         */
        void start(MessageHandler on_msg, DisconnectHandler on_disc);
        
        /**
         * @brief Send data to the client
         * 
         * @param data The data to send
         */
        void send(std::span<const char> data);
        
        /**
         * @brief Get the native socket handle
         * 
         * @return SocketFd The socket file descriptor
         */
        SocketFd native_handle() const { return m_fd; }
        
        /**
         * @brief Close the session
         */
        void close();

    private:
        /** @brief Start asynchronous read operation */
        void do_read();
        /** @brief Start asynchronous write operation */
        void do_write();
        /** @brief Perform TLS handshake */
        void do_tls_handshake();
        /** @brief Callback for read completion */
        void on_read(const boost::system::error_code& ec, size_t bytes);

        /** @brief TCP socket */
        boost::asio::ip::tcp::socket m_socket;
        /** @brief SSL stream for TLS connections */
        std::unique_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket&>> m_ssl_stream;
        /** @brief Socket file descriptor */
        SocketFd m_fd;
        /** @brief Flag indicating if TLS handshake is complete */
        bool m_handshake_done;
        /** @brief Persistent accumulation buffer for received data */
        std::vector<char> m_buffer;
        /** @brief Temporary read buffer */
        std::vector<char> m_temp;
        /** @brief Queue of outgoing messages */
        std::deque<std::vector<char>> m_outbox;
        /** @brief Flag indicating if a write operation is in progress */
        bool m_write_in_progress;
        /** @brief Handler for incoming messages */
        MessageHandler m_on_msg;
        /** @brief Handler for disconnections */
        DisconnectHandler m_on_disc;
    };

    /** @brief Start accepting new connections */
    void do_accept();

    /** @brief Boost.Asio IO context */
    boost::asio::io_context m_io_ctx;
    /** @brief TCP acceptor */
    boost::asio::ip::tcp::acceptor m_acceptor;
    /** @brief SSL context for TLS */
    boost::asio::ssl::context* m_ssl_ctx;
    /** @brief Reactor thread */
    std::thread m_reactor_thread;
    /** @brief Mutex for sessions map */
    std::mutex m_sessions_mutex;
    /** @brief Map of active sessions */
    std::unordered_map<SocketFd, std::shared_ptr<Session>> m_sessions;
    /** @brief Port number */
    Port m_port;
    /** @brief Running flag */
    std::atomic<bool> m_running{false};
    /** @brief Handler for incoming messages */
    MessageHandler m_message_handler;
    /** @brief Handler for new connections */
    ConnectHandler m_connect_handler;
    /** @brief Handler for disconnections */
    DisconnectHandler m_disconnect_handler;
};

} // namespace trading
