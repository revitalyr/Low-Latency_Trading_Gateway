#include <boost/ut.hpp>
#include <iostream>
#include "matching_engine.h"
#include "order_book.h"
#include "message_types.h"
#include "constants/numeric_constants.h"
#include "constants/string_constants.h"
#include <thread>
#include <atomic>

using namespace boost::ut;
using namespace trading;
using namespace trading::defs;

suite matching_engine_tests = [] {
    std::cout << STR_TEST_SUITE_MATCHING_ENGINE << std::endl;
    "OrderBook basic operations"_test = [] {
        std::cout << STR_TEST_ORDERBOOK_BASIC << std::endl;
        auto book = OrderBook(std::string(STR_SYMBOL_BTCUSD));
        expect(book.get_bids().empty());
        expect(book.get_asks().empty());
    };

    "Simple buy/sell match"_test = [] {
        std::cout << STR_TEST_SIMPLE_BUY_SELL << std::endl;
        auto book = OrderBook(std::string(STR_SYMBOL_BTCUSD));
        auto buy_order = Order(TEST_ORDER_ID_1, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), true);
        auto trades1 = book.add_order(buy_order);
        expect(trades1.empty());
        auto sell_order = Order(TEST_ORDER_ID_2, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), false);
        auto trades2 = book.add_order(sell_order);
        expect(trades2.size() == 1u);
        expect(trades2[0].buy_order_id == TEST_ORDER_ID_1);
        expect(trades2[0].sell_order_id == TEST_ORDER_ID_2);
        expect(trades2[0].price == TEST_PRICE_50000);
        expect(trades2[0].quantity == TEST_QUANTITY_10);
        expect(std::string(trades2[0].symbol) == STR_SYMBOL_BTCUSD);
        expect(book.get_bids().empty());
        expect(book.get_asks().empty());
    };

    "Partial fill test"_test = [] {
        std::cout << STR_TEST_PARTIAL_FILL << std::endl;
        auto book = OrderBook(std::string(STR_SYMBOL_BTCUSD));
        auto buy_order = Order(TEST_ORDER_ID_1, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), true);
        book.add_order(buy_order);
        auto sell_order = Order(TEST_ORDER_ID_2, TEST_PRICE_50000, TEST_QUANTITY_5, std::string(STR_SYMBOL_BTCUSD), false);
        auto trades = book.add_order(sell_order);
        expect(trades.size() == 1u);
        expect(trades[0].quantity == TEST_QUANTITY_5);
        expect(book.get_bids().size() == 1u);
        expect(book.get_bids()[0].quantity == TEST_QUANTITY_5);
        expect(book.get_bids()[0].id == TEST_ORDER_ID_1);
    };

    "No match scenario"_test = [] {
        std::cout << STR_TEST_NO_MATCH << std::endl;
        auto book = OrderBook(std::string(STR_SYMBOL_BTCUSD));
        auto buy_order = Order(TEST_ORDER_ID_1, 100, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), true);
        book.add_order(buy_order);
        auto sell_order = Order(TEST_ORDER_ID_2, 101, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), false);
        auto trades = book.add_order(sell_order);
        expect(trades.empty());
        expect(book.get_bids().size() == 1u);
        expect(book.get_asks().size() == 1u);
        expect(book.get_bids()[0].price == 100);
        expect(book.get_asks()[0].price == 101);
    };

    "Cancel order test"_test = [] {
        std::cout << STR_TEST_CANCEL_ORDER << std::endl;
        auto book = OrderBook(std::string(STR_SYMBOL_BTCUSD));
        auto buy_order = Order(TEST_ORDER_ID_1, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), true);
        book.add_order(buy_order);
        expect(book.get_bids().size() == 1u);
        auto cancelled = book.cancel_order(TEST_ORDER_ID_1);
        expect(cancelled);
        expect(book.get_bids().empty());
        auto cancelled2 = book.cancel_order(999);
        expect(not cancelled2);
    };

    "Modify order test"_test = [] {
        std::cout << STR_TEST_MODIFY_ORDER << std::endl;
        auto book = OrderBook(std::string(STR_SYMBOL_BTCUSD));
        auto buy_order = Order(TEST_ORDER_ID_1, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), true);
        book.add_order(buy_order);
        expect(book.get_bids().size() == 1u);
        auto modified = book.modify_order(TEST_ORDER_ID_1, TEST_QUANTITY_15, TEST_PRICE_50001);
        expect(modified);
        expect(book.get_bids().size() == 1u);
        expect(book.get_bids()[0].quantity == TEST_QUANTITY_15);
        expect(book.get_bids()[0].price == TEST_PRICE_50001);
        auto modified2 = book.modify_order(999, 20, 50002);
        expect(not modified2);
    };

    "Multiple symbols isolation test"_test = [] {
        std::cout << STR_TEST_MULTIPLE_SYMBOLS << std::endl;
        auto btc_book = OrderBook(std::string(STR_SYMBOL_BTCUSD));
        auto eth_book = OrderBook(std::string(STR_SYMBOL_ETHUSD));
        auto btc_buy = Order(TEST_ORDER_ID_1, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), true);
        btc_book.add_order(btc_buy);
        auto eth_buy = Order(TEST_ORDER_ID_2, 3000, TEST_QUANTITY_5, std::string(STR_SYMBOL_ETHUSD), true);
        eth_book.add_order(eth_buy);
        expect(btc_book.get_bids().size() == 1u);
        expect(std::string(btc_book.get_bids()[0].symbol) == STR_SYMBOL_BTCUSD);
        expect(eth_book.get_bids().size() == 1u);
        expect(std::string(eth_book.get_bids()[0].symbol) == STR_SYMBOL_ETHUSD);
        auto btc_sell = Order(TEST_ORDER_ID_3, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), false);
        auto btc_trades = btc_book.add_order(btc_sell);
        expect(btc_trades.size() == 1u);
        expect(btc_book.get_bids().empty());
        expect(eth_book.get_bids().size() == 1u);
    };

    "MatchingEngine integration test"_test = [] {
        std::cout << STR_TEST_MATCHING_ENGINE_INTEGRATION << std::endl;
        auto engine = std::make_unique<MatchingEngine>();
        auto captured_trades = std::vector<Trade>();
        std::atomic<bool> trade_processed{false};
        
        engine->set_trade_callback([&](const Trade& trade) {
            captured_trades.push_back(trade);
            trade_processed = true;
        });
        
        // Start the engine to enable order processing
        expect(engine->start().has_value());
        
        auto buy_order = Order(TEST_ORDER_ID_1, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), true);
        engine->add_order(buy_order);
        auto sell_order = Order(TEST_ORDER_ID_2, TEST_PRICE_50000, TEST_QUANTITY_10, std::string(STR_SYMBOL_BTCUSD), false);
        engine->add_order(sell_order);
        
        // Wait for worker thread to process orders
        for (int i = 0; i < TRADE_PROCESSING_MAX_ATTEMPTS && !trade_processed.load(); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(TRADE_PROCESSING_SLEEP_MS));
        }
        
        expect(captured_trades.size() == 1u);
        expect(captured_trades.at(0).buy_order_id == TEST_ORDER_ID_1);
        expect(captured_trades.at(0).sell_order_id == TEST_ORDER_ID_2);
        expect(captured_trades.at(0).price == TEST_PRICE_50000);
        expect(captured_trades.at(0).quantity == TEST_QUANTITY_10);
        
        engine->stop();
    };
};
