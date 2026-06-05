#include "gtest/gtest.h"
#include "server.hpp"

// Тест на корректный парсинг стандартной метрики
TEST(MetricParserTest, ParseValidMetric) {
    MetricServer server(9090); // Порт не важен, сеть не запускаем

    server.parse_and_save("cpu_usage:45.5");
    EXPECT_DOUBLE_EQ(server.get_metric("cpu_usage"), 45.5);
}

// Тест на обработку отрицательных значений
TEST(MetricParserTest, ParseNegativeMetric) {
    MetricServer server(9090);

    server.parse_and_save("temperature:-12.34");
    EXPECT_DOUBLE_EQ(server.get_metric("temperature"), -12.34);
}

// Тест на сломанные данные (мусор вместо числа)
TEST(MetricParserTest, IgnoreInvalidData) {
    MetricServer server(9090);

    server.parse_and_save("memory_load:bad_value");
    // Должно вернуть 0.0, так как парсинг не удался и метрика не создалась
    EXPECT_DOUBLE_EQ(server.get_metric("memory_load"), 0.0);
}

// Тест на пустую строку или строку без двоеточия
TEST(MetricParserTest, NoColonString) {
    MetricServer server(9090);

    server.parse_and_save("invalid_string_format");
    EXPECT_DOUBLE_EQ(server.get_metric("invalid_string_format"), 0.0);
}
