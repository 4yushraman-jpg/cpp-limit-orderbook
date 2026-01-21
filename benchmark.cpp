#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <ctime>
#include <deque>
#include <random>
#include <chrono>

enum OrderType { BUY, SELL };

struct Order {
    int id;
    OrderType type;
    double price;
    int quantity;
    long timestamp;
};

class OrderBook {
private:
    std::map<double, std::deque<Order>, std::greater<double>> bids;
    std::map<double, std::deque<Order>> asks;

public:
    // Optimized: Removed 'trades' vector to save memory bandwidth during pure matching test
    // In real HFT, we would write to a ring buffer instead of a vector.

    void add_order(int id, OrderType type, double price, int quantity) {
        Order new_order = {id, type, price, quantity, 0}; // Timestamp 0 for speed test

        if (type == BUY) {
            match_buy_order(new_order);
        } else {
            match_sell_order(new_order);
        }
    }

    void match_buy_order(Order& order) {
        while (order.quantity > 0 && !asks.empty()) {
            auto best_ask_it = asks.begin();
            if (best_ask_it->first > order.price) break;

            std::deque<Order>& ask_orders = best_ask_it->second;
            Order& sell_order = ask_orders.front();
            
            int trade_qty = std::min(order.quantity, sell_order.quantity);
            
            order.quantity -= trade_qty;
            sell_order.quantity -= trade_qty;

            if (sell_order.quantity == 0) {
                ask_orders.pop_front();
                if (ask_orders.empty()) {
                    asks.erase(best_ask_it);
                }
            }
        }
        if (order.quantity > 0) {
            bids[order.price].push_back(order);
        }
    }

    void match_sell_order(Order& order) {
        while (order.quantity > 0 && !bids.empty()) {
            auto best_bid_it = bids.begin();
            if (best_bid_it->first < order.price) break;

            std::deque<Order>& bid_orders = best_bid_it->second;
            Order& buy_order = bid_orders.front();

            int trade_qty = std::min(order.quantity, buy_order.quantity);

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
        }
    }
};

int main() {
    OrderBook book;
    const int NUM_ORDERS = 1000000; // 1 Million Orders

    std::cout << "Generating " << NUM_ORDERS << " orders in memory...\n";

    // Pre-generate orders to measure MATCHING speed, not random number generation speed
    std::vector<Order> orders;
    orders.reserve(NUM_ORDERS);

    std::mt19937 gen(42); // Fixed seed for reproducibility
    std::uniform_int_distribution<> type_dist(0, 1); // Buy or Sell
    std::uniform_real_distribution<> price_dist(90.0, 110.0); // Price $90 - $110
    std::uniform_int_distribution<> qty_dist(1, 100);

    for (int i = 0; i < NUM_ORDERS; ++i) {
        orders.push_back({
            i, 
            (OrderType)type_dist(gen), 
            (double)((int)(price_dist(gen) * 100)) / 100.0, // Round to 2 decimals
            qty_dist(gen), 
            0
        });
    }

    std::cout << "Starting Benchmark...\n";
    
    // --- START TIMER ---
    auto start = std::chrono::high_resolution_clock::now();

    for (const auto& order : orders) {
        book.add_order(order.id, order.type, order.price, order.quantity);
    }

    // --- STOP TIMER ---
    auto end = std::chrono::high_resolution_clock::now();
    
    std::chrono::duration<double> elapsed = end - start;
    double seconds = elapsed.count();
    double ops_per_sec = NUM_ORDERS / seconds;

    std::cout << "--------------------------------\n";
    std::cout << "Processed " << NUM_ORDERS << " orders in " << seconds << " seconds.\n";
    std::cout << "Throughput: " << (long)ops_per_sec << " orders/second\n";
    std::cout << "Latency: " << (seconds * 1000000000.0 / NUM_ORDERS) << " nanoseconds/order\n";
    std::cout << "--------------------------------\n";

    return 0;
}