#include "server.hpp"
#include <iostream>
#include <chrono>

int main() {
    try {
        MetricServer server(8080);
        server.start();

        std::this_thread::sleep_for(std::chrono::seconds(30));

        server.stop();
    }
    catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
