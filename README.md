# High-Frequency Limit Order Book (C++)

A deterministic, low-latency Limit Order Book (LOB) matching engine written in C++17.  
It features **O(1) Order Matching**, **Static Memory Pooling**, and **Compile-Time Polymorphism** to achieve zero-allocation runtime.

Designed for HFT simulations, it achieves **~19.3 Million orders per second (52ns latency)** on standard hardware by eliminating runtime branching and memory overhead.

---

## 🚀 Performance Benchmarks

All benchmarks run on a single thread (Intel Core i7 / WSL2 Environment).

| Version | Technique                         | Latency | Throughput        | Improvement |
|-------|----------------------------------|--------|------------------|------------|
| v1.0  | std::map (Red-Black Tree)         | 89ns   | 11.2M TPS        | Baseline   |
| v2.0  | std::vector (Direct Access)       | 69ns   | 14.3M TPS        | +27%       |
| v3.0  | Memory Pool (Slab Allocator)      | 63ns   | 15.8M TPS        | +10%       |
| v4.0  | Templates (Branchless)            | 52ns   | 19.3M TPS        | +22%       |

---

## 🛠 Tech Stack

- **Language:** C++17 (Standard Library, POSIX)
- **Build System:** CMake, Make
- **Optimization:**  
  - Template Metaprogramming (`if constexpr`)  
  - Branch Prediction Hints (`__builtin_expect`)  
  - CPU Pinning
- **Analysis:**  
  - `rdtsc` (Time Stamp Counter) for cycle-accurate profiling

---

## 🏗 Architecture & Optimizations

### 1. Direct Access Tables (O(1))

Instead of using tree-based maps (`O(log N)`), the engine maps price ticks directly to array indices.

**Benefit:**  
Eliminates pointer chasing and cache misses associated with traversing node-based structures.

---

### 2. Static Memory Pool (Zero Allocation)

Standard containers (`std::deque`) allocate memory dynamically, causing non-deterministic latency spikes.

**Solution:**  
A pre-allocated "Slab" of `Order` structs is created at startup.

**Mechanism:**  
An intrusive linked list (using integer indices instead of pointers) manages free slots, ensuring zero `malloc/free` calls on the hot path.

---

### 3. Compile-Time Polymorphism

Runtime branches (`if (is_buy) ...`) disrupt the CPU instruction pipeline.

**Solution:**  
Used C++17 `if constexpr` and templates to generate two specialized machine-code functions:
- One strictly for BUYs
- One strictly for SELLs

**Result:**  
The critical matching loop contains no conditional jumps related to order side.

---

## ⚡ Quick Start

### 1. Build the Engine
```bash
mkdir build && cd build
cmake ..
make
```

### 2. Run the Benchmarks
To see the peak performance (v4.0):
```bash
./benchmark_templates
```

```output
Processing 1,000,000 orders...
Throughput: 19,324,209 orders/second
Latency: 51.75 nanoseconds/order
```

```To see the latency jitter/cycle analysis:
sudo ./benchmark_jitter
```

### 3. Run the Demo (Interactive)
```bash
./engine
```
View real-time matching logs, price improvement logic, and book updates.