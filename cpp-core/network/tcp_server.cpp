#include "tcp_server.h"
#include "constants/numeric_constants.h"
#include "constants/string_constants.h"
#include <iostream>

namespace trading {
using namespace trading::defs;

// ---- Session ----------------------------------------------------------------

TCPServer::Session::Session(boost::asio::ip::tcp::socket sock,
                            boost::asio::ssl::context* ssl_ctx,
                            SocketFd fd)
    : m_socket(std::move(sock))
    , m_fd(fd)
    , m_handshake_done(false)
    , m_write_in_progress(false) {
    m_temp.resize(TCP_BUFFER_SIZE);
    if (ssl_ctx) {
        m_ssl_stream = std::make_unique<
            boost::asio::ssl::stream<boost::asio::ip::tcp::socket&>>(
                m_socket, *ssl_ctx);
    }
}

TCPServer::Session::~Session() {
    close();
}

void TCPServer::Session::start(MessageHandler on_msg, DisconnectHandler on_disc) {
    m_on_msg = std::move(on_msg);
    m_on_disc = std::move(on_disc);

    if (m_ssl_stream) {
        do_tls_handshake();
    } else {
        do_read();
    }
}

void TCPServer::Session::close() {
    boost::system::error_code ec;
    if (m_ssl_stream) {
        m_ssl_stream->shutdown(ec);
    }
    m_socket.close(ec);
}

void TCPServer::Session::send(std::span<const char> data) {
    m_outbox.emplace_back(data.begin(), data.end());
    if (!m_write_in_progress) {
        do_write();
    }
}

void TCPServer::Session::do_tls_handshake() {
    auto self = shared_from_this();
    m_ssl_stream->async_handshake(boost::asio::ssl::stream_base::server,
        [this, self](const boost::system::error_code& ec) {
            if (!ec) {
                m_handshake_done = true;
                std::cout << STR_MSG_TLS_HANDSHAKE_COMPLETE << m_fd << ")" << std::endl;
                do_read();
            } else {
                std::cerr << STR_MSG_TLS_HANDSHAKE_FAILED << m_fd
                          << "): " << ec.message() << std::endl;
                if (m_on_disc) m_on_disc(m_fd);
            }
        });
}

void TCPServer::Session::do_read() {
    auto self = shared_from_this();
    auto buf = boost::asio::buffer(m_temp);

    if (m_ssl_stream) {
        m_ssl_stream->async_read_some(buf,
            [this, self](const boost::system::error_code& ec, size_t bytes) {
                on_read(ec, bytes);
            });
    } else {
        m_socket.async_read_some(buf,
            [this, self](const boost::system::error_code& ec, size_t bytes) {
                on_read(ec, bytes);
            });
    }
}

void TCPServer::Session::on_read(const boost::system::error_code& ec, size_t bytes) {
    if (ec) {
        if (ec != boost::asio::error::eof &&
            ec != boost::asio::error::connection_reset) {
            std::cerr << STR_MSG_READ_ERROR << m_fd << "): " << ec.message() << std::endl;
        }
        if (m_on_disc) m_on_disc(m_fd);
        return;
    }

    m_buffer.insert(m_buffer.end(), m_temp.data(), m_temp.data() + bytes);

    if (m_on_msg) {
        while (!m_buffer.empty()) {
            std::span<const char> buf(m_buffer.data(), m_buffer.size());
            size_t consumed = m_on_msg(m_fd, buf);
            if (consumed == 0) break;
            if (consumed > m_buffer.size()) consumed = m_buffer.size();
            m_buffer.erase(m_buffer.begin(),
                           m_buffer.begin() + static_cast<ptrdiff_t>(consumed));
        }
    }

    do_read();
}

void TCPServer::Session::do_write() {
    if (m_outbox.empty()) {
        m_write_in_progress = false;
        return;
    }

    m_write_in_progress = true;
    auto self = shared_from_this();
    auto& msg = m_outbox.front();

    auto handler = [this, self](const boost::system::error_code& ec, size_t) {
        if (ec) {
            std::cerr << STR_MSG_WRITE_ERROR << m_fd << "): " << ec.message() << std::endl;
            if (m_on_disc) m_on_disc(m_fd);
            return;
        }
        m_outbox.pop_front();
        do_write();
    };

    if (m_ssl_stream) {
        boost::asio::async_write(*m_ssl_stream,
            boost::asio::buffer(msg.data(), msg.size()), std::move(handler));
    } else {
        boost::asio::async_write(m_socket,
            boost::asio::buffer(msg.data(), msg.size()), std::move(handler));
    }
}

// ---- TCPServer --------------------------------------------------------------

TCPServer::TCPServer(Port port)
    : m_acceptor(m_io_ctx)
    , m_ssl_ctx(nullptr)
    , m_port(port) {
}

TCPServer::~TCPServer() {
    stop();
}

void TCPServer::set_tls_context(boost::asio::ssl::context* ctx) {
    m_ssl_ctx = ctx;
}

TCPServer::StartResult TCPServer::start() {
    try {
        boost::asio::ip::tcp::endpoint endpoint(boost::asio::ip::tcp::v4(), m_port);
        m_acceptor.open(endpoint.protocol());
        m_acceptor.set_option(boost::asio::ip::tcp::acceptor::reuse_address(true));
        m_acceptor.bind(endpoint);
        m_acceptor.listen(TCP_BACKLOG);

        do_accept();

        m_running.store(true);
        m_reactor_thread = std::thread([this]() {
            try {
                m_io_ctx.run();
            } catch (const std::exception& e) {
                std::cerr << "IO context error: " << e.what() << std::endl;
            }
        });

        std::cout << STR_MSG_TCP_STARTED << m_port
                  << (m_ssl_ctx ? " (TLS)" : "")
                  << STR_MSG_BOOST_ASIO << std::endl;
        return {};
    } catch (const boost::system::system_error& e) {
        return std::unexpected(std::string(STR_MSG_SOCKET_ERROR) + e.what());
    }
}

void TCPServer::do_accept() {
    auto self = shared_from_this();
    m_acceptor.async_accept(
        [this, self](const boost::system::error_code& ec,
                     boost::asio::ip::tcp::socket socket) {
            if (!ec) {
                SocketFd fd = static_cast<SocketFd>(socket.native_handle());

                // Set TCP_NODELAY
                boost::system::error_code nec;
                socket.set_option(boost::asio::ip::tcp::no_delay(true), nec);

                auto session = std::make_shared<Session>(
                    std::move(socket), m_ssl_ctx, fd);

                session->start(m_message_handler, m_disconnect_handler);

                {
                    std::lock_guard<std::mutex> lock(m_sessions_mutex);
                    m_sessions[fd] = session;
                }

                if (m_connect_handler) {
                    m_connect_handler(fd);
                }

                std::cout << STR_MSG_CLIENT_CONNECTED << fd << ")" << std::endl;
            }

            if (m_running.load()) {
                do_accept();
            }
        });
}

void TCPServer::stop() {
    m_running.store(false);

    boost::system::error_code ec;
    m_acceptor.close(ec);

    m_io_ctx.stop();

    if (m_reactor_thread.joinable()) {
        m_reactor_thread.join();
    }

    {
        std::lock_guard<std::mutex> lock(m_sessions_mutex);
        m_sessions.clear();
    }
}

void TCPServer::send(SocketFd client_fd, std::span<const char> data) {
    std::lock_guard<std::mutex> lock(m_sessions_mutex);
    auto it = m_sessions.find(client_fd);
    if (it != m_sessions.end()) {
        it->second->send(data);
    }
}

void TCPServer::set_message_handler(MessageHandler h) {
    m_message_handler = std::move(h);
}

void TCPServer::set_connect_handler(ConnectHandler h) {
    m_connect_handler = std::move(h);
}

void TCPServer::set_disconnect_handler(DisconnectHandler h) {
    m_disconnect_handler = std::move(h);
}

} // namespace trading
