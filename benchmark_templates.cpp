#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include <algorithm>

// Replaced Enum with Compile-Time Constants
constexpr bool BUY = true;
constexpr bool SELL = false;

struct Order {
    int id;
    int price;
    int quantity;
    int next;
};

const int MAX_PRICE = 20000; 
const int MAX_ORDERS = 2000000; 

class TemplateOrderBook {
private:
    std::vector<Order> order_pool;
    int free_head;

    std::vector<int> bids; 
    std::vector<int> asks;
    std::vector<int> bids_tail;
    std::vector<int> asks_tail;

    int max_bid_price = -1;
    int min_ask_price = MAX_PRICE + 1;

public:
    TemplateOrderBook() {
        order_pool.resize(MAX_ORDERS);
        bids.resize(MAX_PRICE + 1, -1);
        asks.resize(MAX_PRICE + 1, -1);
        bids_tail.resize(MAX_PRICE + 1, -1);
        asks_tail.resize(MAX_PRICE + 1, -1);

        for (int i = 0; i < MAX_ORDERS - 1; ++i) {
            order_pool[i].next = i + 1;
        }
        order_pool[MAX_ORDERS - 1].next = -1;
        free_head = 0;
    }

    inline int new_order(int id, int price, int quantity) {
        int idx = free_head;
        free_head = order_pool[idx].next;
        order_pool[idx].id = id;
        order_pool[idx].price = price;
        order_pool[idx].quantity = quantity;
        order_pool[idx].next = -1;
        return idx;
    }

    inline void free_order(int idx) {
        order_pool[idx].next = free_head;
        free_head = idx;
    }

    // --- TEMPLATE MAGIC HERE ---
    // The 'IsBuy' parameter is known at COMPILE TIME.
    // The compiler will generate two separate versions of this function.
    // All "if (IsBuy)" checks will be deleted from the final machine code.
    
    template <bool IsBuy>
    void add_order(int id, int price, int quantity) {
        if constexpr (IsBuy) {
            // --- BUY LOGIC ---
            while (quantity > 0 && min_ask_price <= price && min_ask_price <= MAX_PRICE) {
                int head_idx = asks[min_ask_price];
                if (head_idx == -1) {
                    min_ask_price++;
                    continue;
                }

                Order& sell_order = order_pool[head_idx];
                int trade_qty = std::min(quantity, sell_order.quantity);
                
                quantity -= trade_qty;
                sell_order.quantity -= trade_qty;

                if (sell_order.quantity == 0) {
                    asks[min_ask_price] = sell_order.next;
                    if (asks[min_ask_price] == -1) min_ask_price++;
                    free_order(head_idx);
                }
            }

            if (quantity > 0) {
                int idx = new_order(id, price, quantity);
                if (bids[price] == -1) {
                    bids[price] = idx;
                    bids_tail[price] = idx;
                } else {
                    int tail_idx = bids_tail[price];
                    order_pool[tail_idx].next = idx;
                    bids_tail[price] = idx;
                }
                if (price > max_bid_price) max_bid_price = price;
            }

        } else {
            // --- SELL LOGIC ---
            while (quantity > 0 && max_bid_price >= price && max_bid_price >= 0) {
                int head_idx = bids[max_bid_price];
                if (head_idx == -1) {
                    max_bid_price--;
                    continue;
                }

                Order& buy_order = order_pool[head_idx];
                int trade_qty = std::min(quantity, buy_order.quantity);

                quantity -= trade_qty;
                buy_order.quantity -= trade_qty;

                if (buy_order.quantity == 0) {
                    bids[max_bid_price] = buy_order.next;
                    if (bids[max_bid_price] == -1) max_bid_price--;
                    free_order(head_idx);
                }
            }

            if (quantity > 0) {
                int idx = new_order(id, price, quantity);
                if (asks[price] == -1) {
                    asks[price] = idx;
                    asks_tail[price] = idx;
                } else {
                    int tail_idx = asks_tail[price];
                    order_pool[tail_idx].next = idx;
                    asks_tail[price] = idx;
                }
                if (price < min_ask_price) min_ask_price = price;
            }
        }
    }
};

int main() {
    TemplateOrderBook book;
    const int NUM_ORDERS = 1000000;

    std::cout << "Generating " << NUM_ORDERS << " orders (Templates)...\n";

    // Pre-calculate structure to avoid branch in main loop too
    struct InputOrder { bool is_buy; int id; int price; int quantity; };
    std::vector<InputOrder> orders;
    orders.reserve(NUM_ORDERS);

    std::mt19937 gen(42);
    std::uniform_int_distribution<> type_dist(0, 1);
    std::uniform_int_distribution<> price_dist(9000, 11000);
    std::uniform_int_distribution<> qty_dist(1, 100);

    for (int i = 0; i < NUM_ORDERS; ++i) {
        orders.push_back({(bool)type_dist(gen), i, price_dist(gen), qty_dist(gen)});
    }

    std::cout << "Starting Template Benchmark...\n";
    
    auto start = std::chrono::high_resolution_clock::now();

    for (const auto& o : orders) {
        // Dispatch to the correct template instantiation
        if (o.is_buy) {
            book.add_order<BUY>(o.id, o.price, o.quantity);
        } else {
            book.add_order<SELL>(o.id, o.price, o.quantity);
        }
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