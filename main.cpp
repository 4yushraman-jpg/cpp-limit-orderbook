#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <ctime>
#include <iomanip>
#include <deque>

enum OrderType { BUY, SELL };

struct Order {
    int id;
    OrderType type;
    double price;
    int quantity;
    long timestamp; // For Time-Priority (FIFO)
};

// Trade Event (for logging)
struct Trade {
    int buy_order_id;
    int sell_order_id;
    double price;
    int quantity;
};

class OrderBook {
private:
    // BIDS: Buy Orders (High -> Low). We use greater<double> to sort Descending.
    // Map Key: Price. Value: List of orders at that price (Time Priority).
    std::map<double, std::deque<Order>, std::greater<double>> bids;

    // ASKS: Sell Orders (Low -> High). Default sort is Ascending.
    std::map<double, std::deque<Order>> asks;

public:
    std::vector<Trade> trades; // History of all trades

    // CORE LOGIC: Add an order and try to match it immediately
    void add_order(int id, OrderType type, double price, int quantity) {
        Order new_order = {id, type, price, quantity, (long)std::time(nullptr)};

        if (type == BUY) {
            match_buy_order(new_order);
        } else {
            match_sell_order(new_order);
        }
    }

    // Attempt to match an incoming BUY order against existing SELLS
    void match_buy_order(Order& order) {
        // While the order still needs quantity AND there are sellers available
        while (order.quantity > 0 && !asks.empty()) {
            // Look at the CHEAPEST seller (First item in map)
            auto best_ask_it = asks.begin();
            double ask_price = best_ask_it->first;
            std::deque<Order>& ask_orders = best_ask_it->second;

            // If the seller is too expensive, we can't match. Stop.
            if (ask_price > order.price) break;

            // Match logic
            Order& sell_order = ask_orders.front();
            int trade_qty = std::min(order.quantity, sell_order.quantity);

            // Execute Trade
            trades.push_back({order.id, sell_order.id, ask_price, trade_qty});
            std::cout << "[TRADE] Buy #" << order.id << " matched with Sell #" << sell_order.id 
                      << " : " << trade_qty << " @ $" << ask_price << "\n";

            // Update quantities
            order.quantity -= trade_qty;
            sell_order.quantity -= trade_qty;

            // If sell order is fully filled, remove it
            if (sell_order.quantity == 0) {
                ask_orders.pop_front();
                if (ask_orders.empty()) {
                    asks.erase(best_ask_it); // Remove price level if empty
                }
            }
        }

        // If order is not fully filled, place the rest in BIDS
        if (order.quantity > 0) {
            bids[order.price].push_back(order);
            std::cout << "[BOOK] Buy #" << order.id << " added to book: " 
                      << order.quantity << " @ $" << order.price << "\n";
        }
    }

    // Attempt to match an incoming SELL order against existing BUYS
    void match_sell_order(Order& order) {
        while (order.quantity > 0 && !bids.empty()) {
            // Look at the HIGHEST bidder
            auto best_bid_it = bids.begin();
            double bid_price = best_bid_it->first;
            std::deque<Order>& bid_orders = best_bid_it->second;

            // If the buyer is offering too little, we can't match.
            if (bid_price < order.price) break;

            Order& buy_order = bid_orders.front();
            int trade_qty = std::min(order.quantity, buy_order.quantity);

            trades.push_back({buy_order.id, order.id, bid_price, trade_qty});
            std::cout << "[TRADE] Sell #" << order.id << " matched with Buy #" << buy_order.id 
                      << " : " << trade_qty << " @ $" << bid_price << "\n";

            order.quantity -= trade_qty;
            buy_order.quantity -= trade_qty;

            if (buy_order.quantity == 0) {
                bid_orders.pop_front();
                if (bid_orders.empty()) {
                    bids.erase(best_bid_it);
                }
            }
        }

        if (order.quantity > 0) {
            asks[order.price].push_back(order);
            std::cout << "[BOOK] Sell #" << order.id << " added to book: " 
                      << order.quantity << " @ $" << order.price << "\n";
        }
    }

    void print_book() {
        std::cout << "\n--- ORDER BOOK ---\n";
        std::cout << "ASKS (Sellers wanting high prices):\n";
        // Iterate backwards to show high -> low for Asks visualisation
        for (auto it = asks.rbegin(); it != asks.rend(); ++it) {
             // Sum quantity at this price level
             int total_qty = 0;
             for(const auto& o : it->second) total_qty += o.quantity;
             std::cout << "  $" << std::fixed << std::setprecision(2) << it->first << " : " << total_qty << "\n";
        }

        std::cout << "-----------------\n";
        std::cout << "BIDS (Buyers wanting low prices):\n";
        for (const auto& pair : bids) {
             int total_qty = 0;
             for(const auto& o : pair.second) total_qty += o.quantity;
             std::cout << "  $" << std::fixed << std::setprecision(2) << pair.first << " : " << total_qty << "\n";
        }
        std::cout << "-----------------\n\n";
    }
};

int main() {
    OrderBook book;

    // 1. Add some Sellers (Liquidity)
    std::cout << "1. Adding liquidity (Sellers)...\n";
    book.add_order(1, SELL, 100.50, 10); // Sell 10 @ 100.50
    book.add_order(2, SELL, 101.00, 5);  // Sell 5  @ 101.00
    book.add_order(3, SELL, 100.50, 5);  // Sell 5  @ 100.50 (Time priority test)

    book.print_book();

    // 2. Add a Buyer (Aggressive)
    std::cout << "2. Incoming Aggressive Buy Order...\n";
    book.add_order(4, BUY, 101.00, 12); 
    // Logic: Should eat all 15 shares at 100.50 first? No, only eats 12 shares.
    // Wait! 100.50 is cheaper than 101.00.
    // It should buy 10 from Order #1, then 2 from Order #3.
    // It pays 100.50, NOT 101.00 (Price Improvement).
    
    book.print_book();

    // 3. Add a Buyer (Passive)
    std::cout << "3. Incoming Passive Buy Order...\n";
    book.add_order(5, BUY, 99.00, 20); // Too cheap, goes to book

    book.print_book();

    return 0;
}