#pragma once

#include <cstdint>
#include <string>

namespace trading {

/**
 * @brief Interface for metrics collectors
 * 
 * The IMetricsCollector interface defines the contract for collecting and reporting
 * metrics such as timing measurements and counters. Implementations can send metrics
 * to different backends (e.g., StatsD, Prometheus, custom logging).
 */
class IMetricsCollector {
public:
    virtual ~IMetricsCollector() = default;

    /**
     * @brief Record a timing metric
     * 
     * @param key The metric key/name
     * @param value The timing value in milliseconds
     */
    virtual void timing(const std::string& key, uint64_t value) = 0;
    
    /**
     * @brief Increment a counter metric
     * 
     * @param key The metric key/name
     */
    virtual void increment(const std::string& key) = 0;
};

} // namespace trading
