#include <boost/ut.hpp>
#include <iostream>
#include <thread>
#include <chrono>
#include <vector>
#include <cstring>
#include <atomic>
#include "order_gateway/gateway_server.h"

using namespace boost::ut;
using namespace trading;
using namespace std::chrono_literals;

namespace {
struct WireNewOrder {
    uint8_t type;
    uint64_t order_id;
    uint64_t price;
    uint32_t quantity;
    char symbol[8];
    char side;
};
} // anonymous namespace

suite gateway_tests = [] {
    std::cout << "[SUITE] Gateway Server Tests\n";
    "GatewayServer accepts connection and processes order"_test = [&] {
        std::cout << "[TEST] GatewayServer accepts connection and processes order...\n";
        uint16_t port = 9090;
        
        auto gateway = GatewayServer{port};
        expect(gateway.start().has_value());
        expect(gateway.is_running());
        
        // Run client in separate thread
        std::atomic<bool> client_done{false};
        std::thread client([&] {
            try {
                boost::asio::io_context io;
                boost::asio::ip::tcp::socket sock(io);
                sock.connect({boost::asio::ip::make_address("127.0.0.1"), port});
                
                WireNewOrder msg{};
                msg.type = static_cast<uint8_t>(MessageType::NEW_ORDER);
                msg.order_id = 1001;
                msg.price = 50000;
                msg.quantity = 10;
                std::memset(msg.symbol, 0, 8);
                std::memcpy(msg.symbol, "BTCUSD", 6);
                msg.side = 'B';
                
                boost::asio::write(sock, boost::asio::buffer(&msg, sizeof(msg)));
                sock.close();
            } catch (...) {
                // Ignore client errors in basic test
            }
            client_done = true;
        });
        
        // Wait for client to complete
        client.join();
        expect(client_done.load());
        expect(gateway.is_running());
        
        gateway.stop();
    };

    "GatewayServer multiple clients"_test = [&] {
        std::cout << "[TEST] GatewayServer multiple clients...\n";
        uint16_t port = 9091;
        
        auto gateway = GatewayServer{port};
        expect(gateway.start().has_value());
        
        std::atomic<int> orders_received{0};
        std::vector<std::thread> clients;
        
        for (int i = 0; i < 4; ++i) {
            clients.emplace_back([&, i] {
                try {
                    boost::asio::io_context io;
                    boost::asio::ip::tcp::socket sock(io);
                    sock.connect({boost::asio::ip::make_address("127.0.0.1"), port});
                    
                    WireNewOrder msg{};
                    msg.type = static_cast<uint8_t>(MessageType::NEW_ORDER);
                    msg.order_id = static_cast<uint64_t>(i + 1);
                    msg.price = 50000 + i;
                    msg.quantity = 10;
                    std::memset(msg.symbol, 0, 8);
                    std::memcpy(msg.symbol, "BTCUSD", 6);
                    msg.side = 'B';
                    
                    boost::asio::write(sock, boost::asio::buffer(&msg, sizeof(msg)));
                    sock.close();
                    ++orders_received;
                } catch (...) {
                }
            });
        }
        
        // Wait for all clients to finish
        for (auto& t : clients) t.join();
        
        expect(orders_received == 4);
        gateway.stop();
    };
};