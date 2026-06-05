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
        // if(((tail+1) & (mask)) == head){
        //     return 0;
        // }

        // else{
        //     buffer[tail] = value;
        //     tail= (tail+1) &(mask);
        //     return 1;
        // }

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

        uint64_t current_tail = tail.load(std::memory_order_acquire);         

        if(head==tail){return 0;}
        else{
            uint64_t t = 
            out = buffer[head];
            head = (head+1) & mask;
            return 1;

        }
    }

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

}; 

enum class Side: uint8_t{
    Buy,
    Sell,
};

enum class Order_type :uint8_t{ Market, Limit};

enum class Order_status: uint8_t{
    New,
    Partially_filled,
    Filled,
    Cancelled,
};

struct OrderHot {
    int64_t price;
    uint32_t quantity_remaining;
    Side side;
    Order_type type;
};


struct OrderCold {
    uint64_t order_id;
    uint64_t timestamp;
    uint32_t symbol;
    Order_status status;
};



struct alignas(64) Order{
    uint64_t order_id;
    uint32_t symbol;
    Side side;
    Order_type type;
    Order_status status;
    int64_t price;
    uint32_t quantity_requested;
    uint32_t quantity_filled;
    uint64_t timestamp;
};

int main(){
    std::cout << sizeof(Order) << "\n";
}