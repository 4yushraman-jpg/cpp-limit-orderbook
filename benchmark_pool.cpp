#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include <algorithm>

enum OrderType { BUY, SELL };

struct Order {
    int id;
    int price;
    int quantity;
    int next; // "Pointer" to the next order in the list (index in the pool)
};

const int MAX_PRICE = 20000; 
const int MAX_ORDERS = 2000000; // Pre-allocate enough space for all orders

class PoolOrderBook {
private:
    // --- MEMORY POOL ---
    std::vector<Order> order_pool; // The Slab
    int free_head;                 // Points to the first available slot in the pool

    // --- BOOK ---
    // Instead of queues, these store the INDEX of the first order at this price
    std::vector<int> bids; 
    std::vector<int> asks;
    
    // We also need to track the TAIL to append efficiently (O(1))
    std::vector<int> bids_tail;
    std::vector<int> asks_tail;

    int max_bid_price = -1;
    int min_ask_price = MAX_PRICE + 1;

public:
    PoolOrderBook() {
        // 1. Pre-allocate EVERYTHING. No resize during trading.
        order_pool.resize(MAX_ORDERS);
        bids.resize(MAX_PRICE + 1, -1);
        asks.resize(MAX_PRICE + 1, -1);
        bids_tail.resize(MAX_PRICE + 1, -1);
        asks_tail.resize(MAX_PRICE + 1, -1);

        // 2. Initialize Free List (0 points to 1, 1 points to 2, etc.)
        for (int i = 0; i < MAX_ORDERS - 1; ++i) {
            order_pool[i].next = i + 1;
        }
        order_pool[MAX_ORDERS - 1].next = -1;
        free_head = 0;
    }

    // Allocate from pool (O(1))
    int new_order(int id, int price, int quantity) {
        if (free_head == -1) return -1; // Pool full (Should not happen in test)
        
        int idx = free_head;
        free_head = order_pool[idx].next; // Move head
        
        order_pool[idx].id = id;
        order_pool[idx].price = price;
        order_pool[idx].quantity = quantity;
        order_pool[idx].next = -1;
        
        return idx;
    }

    // Free to pool (O(1))
    void free_order(int idx) {
        order_pool[idx].next = free_head;
        free_head = idx;
    }

    void add_order(int id, OrderType type, int price, int quantity) {
        if (type == BUY) match_buy_order(id, price, quantity);
        else             match_sell_order(id, price, quantity);
    }

    void match_buy_order(int id, int price, int quantity) {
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
                // Remove from Book (Head pop)
                asks[min_ask_price] = sell_order.next;
                if (asks[min_ask_price] == -1) {
                    min_ask_price++; // Price level empty
                }
                free_order(head_idx); // Return to pool
            }
        }

        if (quantity > 0) {
            int idx = new_order(id, price, quantity);
            
            // Add to Tail of Linked List at this price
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
    }

    void match_sell_order(int id, int price, int quantity) {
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
                if (bids[max_bid_price] == -1) {
                    max_bid_price--;
                }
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
};

int main() {
    PoolOrderBook book;
    const int NUM_ORDERS = 1000000;

    std::cout << "Generating " << NUM_ORDERS << " orders (Zero Allocation)...\n";

    // Pre-generate input data structure
    struct InputOrder { int id; OrderType type; int price; int quantity; };
    std::vector<InputOrder> input_orders;
    input_orders.reserve(NUM_ORDERS);

    std::mt19937 gen(42);
    std::uniform_int_distribution<> type_dist(0, 1);
    std::uniform_int_distribution<> price_dist(9000, 11000);
    std::uniform_int_distribution<> qty_dist(1, 100);

    for (int i = 0; i < NUM_ORDERS; ++i) {
        input_orders.push_back({i, (OrderType)type_dist(gen), price_dist(gen), qty_dist(gen)});
    }

    std::cout << "Starting Memory Pool Benchmark...\n";
    
    auto start = std::chrono::high_resolution_clock::now();

    for (const auto& order : input_orders) {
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