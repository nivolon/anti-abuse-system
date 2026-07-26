#pragma once

#include <string>
#include <sstream>
#include <atomic>
#include <iostream>
#include <chrono>
#include <optional>
#include <concepts>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

namespace udpe::questdb {

struct QuestDBConfig {
    std::string host;
    int port;
    std::string table;
    int connection_timeout_ms;
    int retry_attempts;
};

// Minimal, broker-agnostic shape a trade record needs to be loadable into
// QuestDB. Deliberately excludes platform-specific fields (e.g. MT4's
// sl/tp/swaps/magic) - normalization to this common schema happens upstream,
// in the DataTransformer stage.
template<typename T>
concept QuestDBLoadable = requires(const T& t) {
    { t.ticket } -> std::convertible_to<int64_t>;
    { t.login } -> std::convertible_to<int64_t>;
    { t.symbol } -> std::convertible_to<std::string>;
    { t.volume } -> std::convertible_to<double>;
    { t.open_time } -> std::convertible_to<std::chrono::system_clock::time_point>;
    { t.open_price } -> std::convertible_to<double>;
    { t.profit } -> std::convertible_to<double>;
    { t.comment } -> std::convertible_to<std::string>;
    { t.close_time.has_value() } -> std::same_as<bool>;
    { t.close_price.has_value() } -> std::same_as<bool>;
};

namespace detail {

// Escapes commas, spaces, equals signs and backslashes in an ILP tag value.
inline void escapeTagValue(std::ostringstream& out, const std::string& value) {
    for (char c : value) {
        if (c == ',' || c == '=' || c == ' ' || c == '\\') {
            out << '\\';
        }
        out << c;
    }
}

// Escapes a string field value and wraps it in quotes per ILP field syntax.
inline void escapeFieldString(std::ostringstream& out, const std::string& value) {
    out << '"';
    for (char c : value) {
        if (c == '"' || c == '\\') {
            out << '\\';
        }
        out << c;
    }
    out << '"';
}

inline int64_t toUnixNanos(const std::chrono::system_clock::time_point& tp) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(tp.time_since_epoch()).count();
}

} // namespace detail

template<QuestDBLoadable T>
class QuestDBLoader {
private:
    QuestDBConfig config_;
    std::atomic<bool> connected_{false};
    int socket_fd_;

public:
    QuestDBLoader() : socket_fd_(-1) {}

    ~QuestDBLoader() {
        disconnect();
    }

    bool initialize(const QuestDBConfig& cfg) {
        std::cout << "QuestDBLoader: Initializing with host=" << cfg.host << ", port=" << cfg.port << ", table=" << cfg.table << std::endl;
        if (cfg.host.empty() || cfg.port <= 0 || cfg.table.empty()) {
            std::cout << "QuestDBLoader: Invalid configuration - empty host/table or invalid port" << std::endl;
            return false;
        }
        config_ = cfg;
        // Best-effort eager connect. A failed attempt here isn't fatal: write()
        // reconnects lazily on the next send, so a QuestDB instance that isn't
        // up yet doesn't prevent a valid configuration from initializing.
        connect();
        return true;
    }

    // Serializes a trade record to InfluxDB Line Protocol and writes it.
    bool load(const T& data) {
        return write(serialize(data));
    }

    bool write(const std::string& ilp_data) {
        std::cout << "QuestDBLoader: Writing ILP data: " << ilp_data.substr(0, 100) << "..." << std::endl;

        if (!connected_) {
            std::cout << "QuestDBLoader: Not connected, attempting to reconnect" << std::endl;
            if (!connect()) {
                std::cout << "QuestDBLoader: Failed to reconnect" << std::endl;
                return false;
            }
        }

        try {
            bool result = sendToQuestDB(ilp_data);
            std::cout << "QuestDBLoader: Data send result: " << (result ? "SUCCESS" : "FAILED") << std::endl;
            return result;
        } catch (const std::exception& e) {
            std::cout << "QuestDBLoader: Exception during data send: " << e.what() << std::endl;
            connected_ = false;
            return false;
        }
    }

private:
    std::string serialize(const T& data) const {
        std::ostringstream out;
        out << config_.table << ",symbol=";
        detail::escapeTagValue(out, data.symbol);
        out << ' '
            << "ticket=" << data.ticket << "i,"
            << "login=" << data.login << "i,"
            << "volume=" << data.volume << ','
            << "open_price=" << data.open_price << ','
            << "profit=" << data.profit << ','
            << "comment=";
        detail::escapeFieldString(out, data.comment);

        if (data.close_price.has_value()) {
            out << ",close_price=" << *data.close_price;
        }
        if (data.close_time.has_value()) {
            out << ",close_time=" << detail::toUnixNanos(*data.close_time) << "i";
        }

        out << ' ' << detail::toUnixNanos(data.open_time);
        return out.str();
    }

    bool connect() {
        std::cout << "QuestDBLoader: Creating socket..." << std::endl;
        socket_fd_ = socket(AF_INET, SOCK_STREAM, 0);
        if (socket_fd_ < 0) {
            std::cout << "QuestDBLoader: Failed to create socket" << std::endl;
            return false;
        }
        std::cout << "QuestDBLoader: Socket created successfully" << std::endl;

        struct sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(config_.port);

        std::cout << "QuestDBLoader: Resolving host: " << config_.host << std::endl;
        if (inet_pton(AF_INET, config_.host.c_str(), &server_addr.sin_addr) <= 0) {
            std::cout << "QuestDBLoader: Failed to resolve host address" << std::endl;
            close(socket_fd_);
            return false;
        }
        std::cout << "QuestDBLoader: Host resolved successfully" << std::endl;

        std::cout << "QuestDBLoader: Connecting to " << config_.host << ":" << config_.port << std::endl;
        if (::connect(socket_fd_, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            std::cout << "QuestDBLoader: Failed to connect to server" << std::endl;
            close(socket_fd_);
            return false;
        }
        std::cout << "QuestDBLoader: Connected successfully!" << std::endl;

        connected_ = true;
        return true;
    }

    void disconnect() {
        if (socket_fd_ >= 0) {
            close(socket_fd_);
            socket_fd_ = -1;
        }
        connected_ = false;
    }

    bool sendToQuestDB(const std::string& data) {
        // Data is already serialized string
        std::string message = data + "\n";
        std::cout << "QuestDBLoader: Sending message (" << message.length() << " bytes): " << message.substr(0, 200) << std::endl;

        for (int attempt = 0; attempt < config_.retry_attempts; ++attempt) {
            std::cout << "QuestDBLoader: Send attempt " << (attempt + 1) << "/" << config_.retry_attempts << std::endl;

            ssize_t sent = send(socket_fd_, message.c_str(), message.length(), MSG_NOSIGNAL);
            std::cout << "QuestDBLoader: Sent " << sent << " bytes out of " << message.length() << std::endl;

            if (sent == static_cast<ssize_t>(message.length())) {
                std::cout << "QuestDBLoader: Message sent successfully" << std::endl;
                return true;
            }

            std::cout << "QuestDBLoader: Send failed, attempting to reconnect..." << std::endl;
            // Connection broken, try to reconnect
            disconnect();
            if (!connect()) {
                std::cout << "QuestDBLoader: Reconnection failed for attempt " << (attempt + 1) << std::endl;
                continue;
            }
        }

        std::cout << "QuestDBLoader: All send attempts failed" << std::endl;
        return false;
    }
};

} // namespace udpe::questdb
