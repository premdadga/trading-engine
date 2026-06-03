#include <cstdint>
#include <iostream>

enum class Side: uint8_t{
    Buy,
    Sell,
};

enum class order_type :uint8_t{ Market, Limit};

enum class order_status: uint8_t{
    New,
    Partially_filled,
    Filled,
    Cancelled,
};

struct alignas(64) Order{
    uint64_t order_id;
    uint32_t symbol;
    Side side;
    order_type type;
    order_status status;
    int64_t price;
    uint32_t quantity_requested;
    uint32_t quantity_filled;
    uint64_t timestamp;
};

int main(){
    std::cout << sizeof(Order) << "\n";
}