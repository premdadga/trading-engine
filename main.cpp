#include <cstdint>
#include <iostream>

template<typename T>
class RingBuffer{
private:
    uint64_t capacity;
    uint64_t mask;
    T* buffer;

    alignas(64) uint64_t head;
    char _pad1[56];
    
    alignas(64) uint64_t tail;
    char _pad2[56]; 
public:
    RingBuffer(uint64_t cap){
        assert(cap>0);
        assert((cap & (cap-1))==0);
        
        capacity = cap;
        mask = cap-1;
        buffer = new T[capacity];
        head=0;
        tail=0;
    }

    bool push(const T &value){
        if(((tail+1) & (mask)) == head){
            return 0;
        }

        else{
            buffer[tail] = value;
            tail= (tail+1) &(mask);
            return 1;
        }
    }

    bool pop(T& out){
        if(head==tail){return 0;}
        else{
            out = buffer[head];
            head = (head+1) & mask;
            return 1;

        }
    }

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

    ~RingBuffer(
        delete[] buffer;
    );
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