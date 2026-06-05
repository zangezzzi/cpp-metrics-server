#include "server.hpp"
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <charconv>
#include <array>

MetricServer::MetricServer(int port) : port_(port) {}

MetricServer::~MetricServer() {
    stop();
}

void MetricServer::start() {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        throw std::runtime_error("Failed to create socket");
    }

    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port_);

    if (bind(server_fd_, (struct sockaddr*)&address, sizeof(address)) < 0) {
        throw std::runtime_error("Failed to bind to port " + std::to_string(port_));
    }

    if (listen(server_fd_, 10) < 0) {
        throw std::runtime_error("Failed to listen on socket");
    }

    running_ = true;
    std::cout << "[INFO] Server started on port " << port_ << std::endl;

    worker_threads_.emplace_back(&MetricServer::accept_loop, this);
}

void MetricServer::stop() {
    if (!running_) return;
    running_ = false;

    if (server_fd_ != -1) {
        shutdown(server_fd_, SHUT_RDWR);
        close(server_fd_);
    }

    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    std::cout << "[INFO] Server stopped gracefully" << std::endl;
}

void MetricServer::accept_loop() {
    while (running_) {
        sockaddr_in client_addr{};
        socklen_t addr_len = sizeof(client_addr);

        int client_fd = accept(server_fd_, (struct sockaddr*)&client_addr, &addr_len);
        if (client_fd < 0) {
            if (!running_) break;
            std::cerr << "[ERROR] Failed to accept connection" << std::endl;
            continue;
        }

        std::thread([this, client_fd]() {
            handle_client(client_fd);
            }).detach();
    }
}

void MetricServer::handle_client(int client_fd) {
    std::array<char, 1024> buffer;

    while (running_) {
        ssize_t bytes_received = recv(client_fd, buffer.data(), buffer.size() - 1, 0);
        if (bytes_received <= 0) break;

        buffer[bytes_received] = '\0';
        std::string_view data(buffer.data(), bytes_received);

        while (!data.empty() && (data.back() == '\n' || data.back() == '\r')) {
            data.remove_suffix(1);
        }

        if (data == "GET") {
            std::string response;
            {
                std::lock_guard<std::mutex> lock(metrics_mutex_);
                for (const auto& [name, value] : metrics_) {
                    response += name + ":" + std::to_string(value) + "\n";
                }
            }
            if (response.empty()) response = "No metrics yet\n";

            send(client_fd, response.data(), response.size(), 0);
        }
        else {
            parse_and_save(data);
        }
    }
    close(client_fd);
}

void MetricServer::parse_and_save(std::string_view data) {
    size_t colon = data.find(':');
    if (colon == std::string_view::npos) return;

    std::string_view name = data.substr(0, colon);
    std::string_view val_str = data.substr(colon + 1);

    double value = 0;
    auto [ptr, ec] = std::from_chars(val_str.data(), val_str.data() + val_str.size(), value);

    if (ec == std::errc()) {
        update_metric(name, value);
    }
}

void MetricServer::update_metric(std::string_view name, double value) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    metrics_[std::string(name)] = value;
    std::cout << "[METRIC] " << name << " -> " << value << std::endl;
}

double MetricServer::get_metric(std::string_view name) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    auto it = metrics_.find(std::string(name));
    if (it != metrics_.end()) {
        return it->second;
    }
    return 0.0;
}
