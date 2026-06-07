#include "order_book.h"
#include <algorithm>

namespace trading {

OrderBook::OrderBook(Symbol symbol) : m_symbol(std::move(symbol)) {}

OrderBook::Trades OrderBook::add_order(const Order& order) {
    if (order.is_buy) {
        auto it = std::upper_bound(m_bids.begin(), m_bids.end(), order,
            [](const Order& a, const Order& b) { return a.price > b.price; });
        m_bids.insert(it, order);
    } else {
        auto it = std::upper_bound(m_asks.begin(), m_asks.end(), order,
            [](const Order& a, const Order& b) { return a.price < b.price; });
        m_asks.insert(it, order);
    }
    return match();
}

OrderBook::Trades OrderBook::match() {
    Trades trades;
    
    while (!m_bids.empty() && !m_asks.empty()) {
        Order& best_bid = m_bids.front();
        Order& best_ask = m_asks.front();
        
        if (best_bid.price >= best_ask.price) {
            uint64_t quantity = std::min(best_bid.quantity, best_ask.quantity);
            
            trades.emplace_back(
                best_bid.id,
                best_ask.id,
                best_ask.price,
                quantity,
                m_symbol
            );
            
            best_bid.quantity -= quantity;
            best_ask.quantity -= quantity;
            
            if (best_bid.quantity == 0) m_bids.erase(m_bids.begin());
            if (best_ask.quantity == 0) m_asks.erase(m_asks.begin());
        } else {
            break;
        }
    }
    return trades;
}

bool OrderBook::cancel_order(uint64_t order_id) {
    if (find_and_erase(m_bids, order_id)) return true;
    if (find_and_erase(m_asks, order_id)) return true;
    return false;
}

bool OrderBook::modify_order(uint64_t order_id, uint32_t new_quantity, uint64_t new_price) {
    auto found = find_and_erase_copy(m_bids, order_id);
    if (!found) found = find_and_erase_copy(m_asks, order_id);

    if (found) {
        Order ord = std::move(*found);
        ord.quantity = new_quantity;
        ord.price = new_price;
        add_order(ord);
        return true;
    }
    return false;
}

bool OrderBook::find_and_erase(Orders& orders, uint64_t order_id) {
    auto it = std::find_if(orders.begin(), orders.end(),
        [order_id](const Order& o) { return o.id == order_id; });
    if (it == orders.end()) return false;
    orders.erase(it);
    return true;
}

std::expected<Order, ParseError> OrderBook::find_and_erase_copy(Orders& orders, uint64_t order_id) {
    auto it = std::find_if(orders.begin(), orders.end(),
        [order_id](const Order& o) { return o.id == order_id; });
    if (it == orders.end()) return std::unexpected(ParseError::Unknown);
    Order copy = std::move(*it);
    orders.erase(it);
    return copy;
}

}