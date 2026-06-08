#include <cstdint>
#include <iostream>
#include <cassert>
#include <atomic>

template<typename T, size_t Capacity>
class RingBuffer{
    static_assert((Capacity & (Capacity -1))==0,"Capacity must be a power of 2.");
    static_assert(Capacity>0, "Capacity should be more than 1");
    static constexpr size_t MASK = Capacity-1;
private:
    T buffer[Capacity];
    alignas(64) std::atomic<uint64_t> head{0};
    char _pad1[64-sizeof(std::atomic<uint64_t>)];
    alignas(64) std::atomic<uint64_t> tail{0};
    char _pad2[64-sizeof(std::atomic<uint64_t>)];

public:
    bool push(const T &value){
        uint64_t current_tail = tail.load(std::memory_order_relaxed);

        uint64_t next_tail = (current_tail+1) & MASK;
        uint64_t current_head = head.load(std::memory_order_acquire);

        if(current_head==next_tail){
            return false;
        }

        buffer[current_tail] = value;
        
        tail.store(next_tail, std::memory_order_release);
        return true;
    }

    bool pop(T& out){

        uint64_t current_head = head.load(std::memory_order_relaxed);
        //memory barriers
        uint64_t current_tail = tail.load(std::memory_order_acquire);         

        if(current_head==current_tail){return false;}

        out = buffer[current_head];
        uint64_t next_head = (current_head+1) & MASK;
        
        head.store(next_head, std::memory_order_release);
        return true;
    }

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

}; 

enum class MessageType:uint8_t{
    NewOrder,
    CancelOrder,
    ModifyOrder,
};

enum class Side: uint8_t{
    Buy,
    Sell,
};

enum class OrderType :uint8_t{ Market, Limit};

enum class OrderStatus: uint8_t{
    New,
    Partially_filled,
    Filled,
    Cancelled,
};

struct NewOrderMessage{
    MessageType type;
    uint64_t order;
    uint32_t symbol;
    int64_t price;
    uint32_t quantity;
    Side side;
    OrderType type;
};

struct CancelOrderMessage{
    MessageType type;
    uint64_t order_id;
    uint32_t symbol;
};

struct OrderHot {
    int64_t price;
    uint32_t quantity_remaining;
    Side side;
    OrderType type;
};


struct OrderCold {
    uint64_t order_id;
    uint64_t timestamp;
    uint32_t symbol;
    OrderStatus status;
};



struct alignas(64) Order{
    uint64_t order_id;
    uint32_t symbol;
    Side side;
    OrderType type;
    OrderStatus status;
    int64_t price;
    uint32_t quantity_requested;
    uint32_t quantity_filled;
    uint64_t timestamp;
};

int main(){
    std::cout << sizeof(Order) << "\n";
}