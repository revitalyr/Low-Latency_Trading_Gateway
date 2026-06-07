#include <boost/ut.hpp>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <string>
#include <iostream>
#include "lockfree_queue.h"
#include "message_types.h"
#include "constants/numeric_constants.h"
#include "constants/string_constants.h"

using namespace boost::ut;
using namespace trading;
using namespace trading::defs;

suite lockfree_queue_tests = [] {
    "Queue construction and empty check"_test = [] {
        std::cout << STR_TEST_QUEUE_CONSTRUCTION << std::endl;
        auto queue = LockFreeQueue<int, LOCKFREE_QUEUE_SMALL_SIZE>();
        expect(queue.empty());
    };

    "Simple Enqueue Dequeue"_test = [] {
        std::cout << STR_TEST_SIMPLE_ENQUEUE_DEQUEUE << std::endl;
        auto queue = LockFreeQueue<int, LOCKFREE_QUEUE_SMALL_SIZE>();
        expect(queue.push(42).has_value());
        expect(not queue.empty());
        auto val = queue.pop();
        expect(val.has_value());
        expect(*val == 42_i);
        expect(queue.empty());
    };

    "FIFO Ordering"_test = [] {
        std::cout << STR_TEST_FIFO_ORDERING << std::endl;
        auto queue = LockFreeQueue<int, LOCKFREE_QUEUE_SMALL_SIZE>();
        expect(queue.push(1).has_value());
        expect(queue.push(2).has_value());
        expect(queue.push(3).has_value());
        auto v1 = queue.pop();
        auto v2 = queue.pop();
        auto v3 = queue.pop();
        expect(v1.has_value() && *v1 == 1_i);
        expect(v2.has_value() && *v2 == 2_i);
        expect(v3.has_value() && *v3 == 3_i);
    };

    "Queue full scenario"_test = [] {
        std::cout << STR_TEST_QUEUE_FULL << std::endl;
        auto queue = LockFreeQueue<int, 2>();
        expect(queue.push(1).has_value());
        expect(queue.push(2).has_value());
        expect(not queue.push(3).has_value()) << "Queue should be full";
    };

    "Multi-producer/Consumer Stress Test"_test = [] {
        std::cout << STR_TEST_MULTI_PRODUCER_CONSUMER << std::endl;
        auto queue = LockFreeQueue<Order, LOCKFREE_QUEUE_SIZE>();
        const int num_producers = NUM_PRODUCERS;
        const int items_per_producer = ITEMS_PER_PRODUCER;
        auto producers = std::vector<std::jthread>();
        auto consumers = std::vector<std::jthread>();
        std::atomic<int> items_consumed{0};
        const int total_items = num_producers * items_per_producer;
        
        consumers.push_back(std::jthread([&](std::stop_token stop) {
            while(!stop.stop_requested() && items_consumed < total_items) {
                auto result = queue.pop();
                if(result.has_value()) {
                    items_consumed++;
                } else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
            }
        }));
        for(int i = 0; i < num_producers; i++) {
            producers.push_back(std::jthread([&, i](std::stop_token) {
                for(int j = 0; j < items_per_producer; j++) {
                    auto order = Order(
                        static_cast<uint64_t>(i * items_per_producer + j),
                        TEST_PRICE_50000 + i,
                        TEST_QUANTITY_10,
                        std::string(STR_SYMBOL_BTCUSD),
                        true
                    );
                    bool pushed = false;
                    while(!pushed) {
                        auto res = queue.push(order);
                        pushed = res.has_value();
                        if(!pushed) {
                            std::this_thread::yield();
                        }
                    }
                }
            }));
        }
        for(auto& t : producers) {
            t.join();
        }
        // Give consumer time to finish
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        expect(items_consumed == total_items);
    };
};
