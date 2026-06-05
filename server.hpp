#pragma once

#include <string>
#include <string_view>
#include <unordered_map>
#include <mutex>
#include <vector>
#include <thread>
#include <atomic>

class MetricServer {
public:
    MetricServer(int port);
    ~MetricServer();

    void start();
    void stop();

    // Открытые методы для тестирования ядра
    void parse_and_save(std::string_view data);
    double get_metric(std::string_view name);

private:
    void accept_loop();
    void handle_client(int client_fd);
    void update_metric(std::string_view name, double value);

    int port_;
    int server_fd_{ -1 };
    std::atomic<bool> running_{ false };

    // Хранилище метрик и мьютекс защиты
    std::unordered_map<std::string, double> metrics_;
    std::mutex metrics_mutex_;

    // Потоки сервера
    std::vector<std::thread> worker_threads_;
};

