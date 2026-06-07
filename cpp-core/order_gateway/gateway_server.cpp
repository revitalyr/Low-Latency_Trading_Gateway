#include "gateway_server.h"
#include "constants/numeric_constants.h"
#include "constants/string_constants.h"
#include <iostream>
#include <chrono>
#include <random>
#include <sstream>

namespace trading {
using namespace trading::defs;

GatewayServer::GatewayServer(Port port, IMessageParser* parser)
    : m_port(port), m_statsd(STATS_D_HOST, STATS_D_PORT), m_parser(parser ? parser : &m_default_parser)
    , m_ssl_ctx(boost::asio::ssl::context::tlsv12_server) {
    m_tcp_server = std::make_shared<TCPServer>(port);
    m_matching_engine = std::make_unique<MatchingEngine>(&m_statsd);
    
    // Set up session handlers
    m_tcp_server->set_connect_handler([this](int client_fd) {
        register_client(client_fd);
    });
    m_tcp_server->set_disconnect_handler([this](int client_fd) {
        unregister_client(client_fd);
    });

    // Set up message handler (returns bytes consumed; 0 = need more data)
    m_tcp_server->set_message_handler([this](int client_fd, std::span<const char> data) -> size_t {
        if (data.size() < sizeof(MessageHeader)) {
            return 0;
        }

        MessageHeader header = m_parser->parse_header(data);
        if (data.size() < header.length) {
            return 0;
        }

        auto payload = data.subspan(sizeof(MessageHeader), header.length - sizeof(MessageHeader));
        if (!m_parser->validate_message(header, payload)) {
            std::cerr << STR_ERROR_INVALID_MESSAGE << std::endl;
            return header.length;
        }

        switch (header.type) {
            case MessageType::NEW_ORDER: {
                auto order_opt = m_parser->parse_new_order(payload);
                if (!order_opt) {
                    std::cerr << STR_ERROR_INVALID_NEW_ORDER << std::endl;
                    return header.length;
                }
                handle_new_order(client_fd, *order_opt);
                break;
            }
            case MessageType::CANCEL_ORDER: {
                CancelOrder order = m_parser->parse_cancel_order(payload);
                handle_cancel_order(client_fd, order);
                break;
            }
            case MessageType::MODIFY_ORDER: {
                ModifyOrder order = m_parser->parse_modify_order(payload);
                handle_modify_order(client_fd, order);
                break;
            }
            default:
                std::cerr << STR_ERROR_UNKNOWN_MESSAGE_TYPE << static_cast<int>(header.type) << std::endl;
                break;
        }

        return header.length;
    });

    // Setup trade callback from matching engine
    m_matching_engine->set_trade_callback([this](const Trade& trade) {
        int buyer_fd = -1;
        int seller_fd = -1;

        // Look up FDs safely
        {
            std::lock_guard<Mutex> lock(m_session_mutex);
            if (m_order_to_client.contains(trade.buy_order_id)) {
                buyer_fd = m_order_to_client[trade.buy_order_id];
            }
            if (m_order_to_client.contains(trade.sell_order_id)) {
                seller_fd = m_order_to_client[trade.sell_order_id];
            }
        }

        // Notify buyer
        if (buyer_fd != -1) {
            send_trade_notification(buyer_fd, trade);
        }
        // Notify seller
        if (seller_fd != -1) {
            send_trade_notification(seller_fd, trade);
        }
    });
}

bool GatewayServer::load_tls_certificate(const std::string& cert_path, const std::string& key_path) {
    boost::system::error_code ec;
    m_ssl_ctx.set_password_callback([](std::size_t, boost::asio::ssl::context_base::password_purpose) {
        return std::string();
    });

    m_ssl_ctx.use_certificate_file(cert_path, boost::asio::ssl::context::pem, ec);
    if (ec) {
        std::cerr << STR_ERROR_CERT_LOAD << ec.message() << std::endl;
        return false;
    }

    m_ssl_ctx.use_private_key_file(key_path, boost::asio::ssl::context::pem, ec);
    if (ec) {
        std::cerr << STR_ERROR_KEY_LOAD << ec.message() << std::endl;
        return false;
    }

    m_use_tls = true;
    return true;
}

GatewayServer::~GatewayServer() {
    stop();
}

GatewayServer::StartResult GatewayServer::start() {
    auto match_res = m_matching_engine->start();
    if (!match_res) {
        return std::unexpected(std::string(STR_ERROR_START_MATCHING_ENGINE) + match_res.error());
    }

    if (m_use_tls) {
        m_tcp_server->set_tls_context(&m_ssl_ctx);
    }

    auto tcp_res = m_tcp_server->start();
    if (!tcp_res) {
        m_matching_engine->stop();
        return std::unexpected(std::string(STR_ERROR_START_TCP_SERVER) + tcp_res.error());
    }

    m_running.store(true);
    std::cout << STR_MSG_GATEWAY_STARTED << std::endl;
    return {};
}

void GatewayServer::stop() {
    if (!m_running.load()) {
        return;
    }
    
    m_running.store(false);
    
    if (m_tcp_server) {
        m_tcp_server->stop();
    }
    
    if (m_matching_engine) {
        m_matching_engine->stop();
    }
    
    m_client_sessions.clear();
    std::cout << STR_MSG_GATEWAY_STOPPED << std::endl;
}

void GatewayServer::handle_new_order(int client_fd, const NewOrder& order) {
    std::string symbol(order.symbol, strnlen(order.symbol, sizeof(order.symbol)));
    
    // Map order to client for future trade notifications
    {
        std::lock_guard<Mutex> lock(m_session_mutex);
        m_order_to_client[order.order_id] = client_fd;
    }
    
    try {
        // Add order to matching engine
        trading::Order core_order(order.order_id, order.price, order.quantity, symbol, order.side == STR_SIDE_BUY);
        m_matching_engine->add_order(core_order);
        
        // Send acceptance
        send_order_ack(client_fd, order.order_id, true, STR_EMPTY);
        
        std::cout << STR_MSG_NEW_ORDER_PROCESSED << symbol << " " << order.quantity 
                  << " @ " << order.price << (order.side == STR_SIDE_BUY ? STR_MSG_BUY : STR_MSG_SELL) << std::endl;
        
    } catch (const std::exception& e) {
        send_order_ack(client_fd, order.order_id, false, e.what());
        std::cerr << STR_ERROR_PROCESSING_ORDER << e.what() << std::endl;
    }
}

void GatewayServer::handle_cancel_order(int client_fd, const CancelOrder& order) {
    try {
        bool success = m_matching_engine->cancel_order(order.order_id);
        send_order_ack(client_fd, order.order_id, success, 
                      success ? STR_EMPTY : STR_ERROR_CANCEL_REJECTED);
        
        std::cout << STR_MSG_CANCEL_ORDER_PROCESSED << order.order_id 
                  << (success ? STR_MSG_ORDER_SUCCESS : STR_MSG_ORDER_FAILED) << std::endl;
        
    } catch (const std::exception& e) {
        send_order_ack(client_fd, order.order_id, false, e.what());
        std::cerr << STR_ERROR_CANCELLING_ORDER << e.what() << std::endl;
    }
}

void GatewayServer::handle_modify_order(int client_fd, const ModifyOrder& order) {
    try {
        bool success = m_matching_engine->modify_order(order.order_id, order.new_quantity, order.new_price);
        send_order_ack(client_fd, order.order_id, success, 
                      success ? STR_EMPTY : STR_ERROR_MODIFY_REJECTED);
        
        std::cout << STR_MSG_MODIFY_ORDER_PROCESSED << order.order_id 
                  << (success ? STR_MSG_ORDER_SUCCESS : STR_MSG_ORDER_FAILED) << std::endl;
        
    } catch (const std::exception& e) {
        send_order_ack(client_fd, order.order_id, false, e.what());
        std::cerr << STR_ERROR_MODIFYING_ORDER << e.what() << std::endl;
    }
}

void GatewayServer::send_order_ack(int client_fd, uint64_t order_id, bool accepted, const std::string& reason) {
    OrderAck ack{};
    ack.order_id = order_id;
    ack.accepted = accepted;
    ack.timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    strncpy(ack.reason, reason.c_str(), sizeof(ack.reason) - 1);
    ack.reason[sizeof(ack.reason) - 1] = '\0';

    char buffer[sizeof(MessageHeader) + sizeof(OrderAck)];
    size_t message_size = m_parser->serialize_order_ack(ack, std::span(buffer));

    if (message_size > 0 && m_tcp_server) {
        m_tcp_server->send(client_fd, std::span<const char>(buffer, message_size));
    }
}

void GatewayServer::send_trade_notification(int client_fd, const ::trading::Trade& trade) {
    char buffer[sizeof(MessageHeader) + sizeof(Trade)];
    size_t message_size = m_parser->serialize_trade(trade, std::span(buffer));

    if (message_size > 0 && m_tcp_server) {
        m_tcp_server->send(client_fd, std::span<const char>(buffer, message_size));
    }
}

std::string GatewayServer::generate_session_id() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(SESSION_ID_MIN, SESSION_ID_MAX);
    
    std::stringstream ss;
    ss << STR_SESSION_PREFIX << dis(gen);
    return ss.str();
}

void GatewayServer::register_client(int client_fd) {
    std::string session_id = generate_session_id();
    {
        std::lock_guard<Mutex> lock(m_session_mutex);
        m_client_sessions[client_fd] = session_id;
    }
    std::cout << STR_MSG_CLIENT_REGISTERED << client_fd << " -> " << session_id << std::endl;
}

void GatewayServer::unregister_client(int client_fd) {
    std::string session_id;
    {
        std::lock_guard<Mutex> lock(m_session_mutex);
        auto it = m_client_sessions.find(client_fd);
        if (it != m_client_sessions.end()) {
            session_id = it->second;
            m_client_sessions.erase(it);
        }
        
        // Clean up associated orders mapping
        // Note: In high-load systems, we might use a separate index or lazy cleanup
        std::erase_if(m_order_to_client, [client_fd](const auto& item) {
            return item.second == client_fd;
        });
    }
    
    if (!session_id.empty()) {
        std::cout << STR_MSG_CLIENT_UNREGISTERED << session_id << std::endl;
    }
}

} // namespace trading
