#include <iostream>
#include <vector>
#include <deque>
#include <chrono>
#include <random>
#include <algorithm>

enum OrderType { BUY, SELL };

struct Order {
    int id;
    OrderType type;
    int price; // Price in "ticks" (e.g., 10050 = $100.50)
    int quantity;
};

// Maximum possible price in our simulation (e.g., $200.00)
const int MAX_PRICE = 20000; 

class FastOrderBook {
private:
    // DIRECT ACCESS TABLES (O(1) Lookup)
    // Index = Price. Value = Queue of orders at that price.
    std::vector<std::deque<Order>> bids; 
    std::vector<std::deque<Order>> asks;

    // Track the "Top of Book" to avoid scanning the array
    int max_bid_price = -1;
    int min_ask_price = MAX_PRICE + 1;

public:
    FastOrderBook() {
        bids.resize(MAX_PRICE + 1);
        asks.resize(MAX_PRICE + 1);
    }

    void add_order(int id, OrderType type, int price, int quantity) {
        Order new_order = {id, type, price, quantity};

        if (type == BUY) {
            match_buy_order(new_order);
        } else {
            match_sell_order(new_order);
        }
    }

    void match_buy_order(Order& order) {
        // While there is a seller willing to sell cheap enough...
        while (order.quantity > 0 && min_ask_price <= order.price && min_ask_price <= MAX_PRICE) {
            std::deque<Order>& ask_queue = asks[min_ask_price];

            // If this price level is empty (stale index), move to next price
            if (ask_queue.empty()) {
                min_ask_price++;
                continue;
            }

            Order& sell_order = ask_queue.front();
            int trade_qty = std::min(order.quantity, sell_order.quantity);

            order.quantity -= trade_qty;
            sell_order.quantity -= trade_qty;

            if (sell_order.quantity == 0) {
                ask_queue.pop_front();
                // If we cleared this price level, move pointer up
                if (ask_queue.empty()) {
                    min_ask_price++;
                }
            }
        }

        // If not filled, rest in the book
        if (order.quantity > 0) {
            bids[order.price].push_back(order);
            if (order.price > max_bid_price) {
                max_bid_price = order.price;
            }
        }
    }

    void match_sell_order(Order& order) {
        // While there is a buyer willing to pay enough...
        while (order.quantity > 0 && max_bid_price >= order.price && max_bid_price >= 0) {
            std::deque<Order>& bid_queue = bids[max_bid_price];

            if (bid_queue.empty()) {
                max_bid_price--;
                continue;
            }

            Order& buy_order = bid_queue.front();
            int trade_qty = std::min(order.quantity, buy_order.quantity);

            order.quantity -= trade_qty;
            buy_order.quantity -= trade_qty;

            if (buy_order.quantity == 0) {
                bid_queue.pop_front();
                if (bid_queue.empty()) {
                    max_bid_price--;
                }
            }
        }

        if (order.quantity > 0) {
            asks[order.price].push_back(order);
            if (order.price < min_ask_price) {
                min_ask_price = order.price;
            }
        }
    }
};

int main() {
    FastOrderBook book;
    const int NUM_ORDERS = 1000000;

    std::cout << "Generating " << NUM_ORDERS << " orders (O(1) Structure)...\n";

    std::vector<Order> orders;
    orders.reserve(NUM_ORDERS);

    std::mt19937 gen(42);
    std::uniform_int_distribution<> type_dist(0, 1);
    std::uniform_int_distribution<> price_dist(9000, 11000); // 90.00 to 110.00
    std::uniform_int_distribution<> qty_dist(1, 100);

    for (int i = 0; i < NUM_ORDERS; ++i) {
        orders.push_back({i, (OrderType)type_dist(gen), price_dist(gen), qty_dist(gen)});
    }

    std::cout << "Starting O(1) Benchmark...\n";
    
    auto start = std::chrono::high_resolution_clock::now();

    for (const auto& order : orders) {
        book.add_order(order.id, order.type, order.price, order.quantity);
    }

    auto end = std::chrono::high_resolution_clock::now();
    
    std::chrono::duration<double> elapsed = end - start;
    double seconds = elapsed.count();
    
    std::cout << "--------------------------------\n";
    std::cout << "Processed " << NUM_ORDERS << " orders in " << seconds << " seconds.\n";
    std::cout << "Throughput: " << (long)(NUM_ORDERS / seconds) << " orders/second\n";
    std::cout << "Latency: " << (seconds * 1e9 / NUM_ORDERS) << " nanoseconds/order\n";
    std::cout << "--------------------------------\n";

    return 0;
}
