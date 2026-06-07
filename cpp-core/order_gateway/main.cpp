#include "gateway_server.h"
#include "constants/numeric_constants.h"
#include "constants/string_constants.h"
#include <iostream>
#include <charconv>
#include <cstring>
#include <csignal>
#include <boost/asio.hpp>

using namespace trading;
using namespace trading::defs;

GatewayServer* gateway = nullptr;

int main(int argc, char* argv[]) {
    uint16_t port = DEFAULT_GATEWAY_PORT;
    std::string cert_path, key_path;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], STR_ARG_CERT) == 0 && i + 1 < argc) {
            cert_path = argv[++i];
        } else if (std::strcmp(argv[i], STR_ARG_KEY) == 0 && i + 1 < argc) {
            key_path = argv[++i];
        } else if (argv[i][0] != '-') {
            uint32_t raw = 0;
            auto [ptr, ec] = std::from_chars(argv[i], argv[i] + std::strlen(argv[i]), raw);
            if (ec != std::errc{} || raw < MIN_PORT || raw > MAX_PORT) {
                std::cerr << STR_ERROR_INVALID_PORT << argv[i] << STR_ERROR_PORT_RANGE << std::endl;
                return 1;
            }
            port = static_cast<uint16_t>(raw);
        }
    }

    try {
        std::cout << STR_MSG_STARTING_GATEWAY << port << std::endl;

        GatewayServer server(port);
        gateway = &server;

        if (!cert_path.empty() && !key_path.empty()) {
            if (!server.load_tls_certificate(cert_path, key_path)) {
                std::cerr << STR_ERROR_TLS_CERT << std::endl;
                return 1;
            }
            std::cout << STR_MSG_TLS_ENABLED << cert_path << ")" << std::endl;
        }

        auto result = server.start();
        if (!result) {
            std::cerr << STR_ERROR_FATAL << result.error() << std::endl;
            return 1;
        }

        std::cout << STR_MSG_SERVER_RUNNING << std::endl;

        // Wait for shutdown
        while (server.is_running()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(SERVER_SHUTDOWN_CHECK_INTERVAL_MS));
        }

        std::cout << STR_MSG_SERVER_STOPPED << std::endl;

    } catch (const std::exception& e) {
        std::cerr << STR_ERROR_GENERIC << e.what() << std::endl;
        return 1;
    }

    return 0;
}
