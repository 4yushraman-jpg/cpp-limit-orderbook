#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include <algorithm>

// --- COMPILER HINTS ---
// Tell the compiler which branch is more probable to optimize assembly layout
#define LIKELY(x)       __builtin_expect((x), 1)
#define UNLIKELY(x)     __builtin_expect((x), 0)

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

class OptimizedOrderBook {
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
    OptimizedOrderBook() {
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

    template <bool IsBuy>
    void add_order(int id, int price, int quantity) {
        if constexpr (IsBuy) {
            // OPTIMIZATION 3: Local Cache of Class Member
            // Keep 'current_ask' in a CPU Register to avoid repetitive memory lookups
            int current_ask = min_ask_price;

            while (LIKELY(quantity > 0 && current_ask <= price && current_ask <= MAX_PRICE)) {
                int head_idx = asks[current_ask];
                
                if (UNLIKELY(head_idx == -1)) {
                    current_ask++;
                    continue;
                }

                Order& sell_order = order_pool[head_idx];
                int trade_qty = std::min(quantity, sell_order.quantity);
                
                quantity -= trade_qty;
                sell_order.quantity -= trade_qty;

                if (sell_order.quantity == 0) {
                    asks[current_ask] = sell_order.next;
                    if (asks[current_ask] == -1) current_ask++;
                    free_order(head_idx);
                }
            }
            
            // Write back to memory only once
            min_ask_price = current_ask;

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
            // --- SELL LOGIC (Mirrored) ---
            int current_bid = max_bid_price;

            while (LIKELY(quantity > 0 && current_bid >= price && current_bid >= 0)) {
                int head_idx = bids[current_bid];
                
                if (UNLIKELY(head_idx == -1)) {
                    current_bid--;
                    continue;
                }

                Order& buy_order = order_pool[head_idx];
                int trade_qty = std::min(quantity, buy_order.quantity);

                quantity -= trade_qty;
                buy_order.quantity -= trade_qty;

                if (buy_order.quantity == 0) {
                    bids[current_bid] = buy_order.next;
                    if (bids[current_bid] == -1) current_bid--;
                    free_order(head_idx);
                }
            }
            
            max_bid_price = current_bid;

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
    OptimizedOrderBook book;
    const int NUM_ORDERS = 1000000;

    std::cout << "Generating " << NUM_ORDERS << " orders (Prefetch + Hints)...\n";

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

    std::cout << "Starting Optimized Benchmark...\n";
    
    auto start = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < orders.size(); ++i) {
        // OPTIMIZATION 1: Software Prefetching
        // Tell CPU to fetch the order located 16 spots ahead into L1 Cache.
        // This ensures that by the time loop reaches i+16, data is waiting.
        if (i + 16 < orders.size()) {
            __builtin_prefetch(&orders[i + 16], 0, 3);
        }

        const auto& o = orders[i];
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