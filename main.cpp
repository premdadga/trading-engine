#include <cstdint>
#include <iostream>
#include <cassert>
#include <atomic>
#include <new>
#include <cstddef>

template<typename T, size_t Capacity>
class RingBuffer{
    static_assert((Capacity & (Capacity -1))==0,"Capacity must be a power of 2.");
    static_assert(Capacity>0, "Capacity should be more than 1");
    static constexpr size_t MASK = Capacity-1;
private:
    alignas(T) std::byte buffer[Capacity * sizeof(T)];
    // alignas(T) std::byte buffer[Capacity][sizeof(T)] this also is same but at each capacity val it creates another sizeof(T)
    alignas(64) std::atomic<uint64_t> head{0};
    char _pad1[64-sizeof(std::atomic<uint64_t>)];
    alignas(64) std::atomic<uint64_t> tail{0};
    char _pad2[64-sizeof(std::atomic<uint64_t>)];

public:
    RingBuffer() = default;
    T* ptr(size_t index){
        return std::launder(reinterpret_cast<T*>(&buffer[index])
    );
    }

    const T* ptr(size_t index) const{
        return std::launder(reinterpret_cast<const T*>(&buffer[index])
    );
    }


    bool push(const T &value){
        uint64_t current_tail = tail.load(std::memory_order_relaxed);

        uint64_t next_tail = (current_tail+1) & MASK;
        uint64_t current_head = head.load(std::memory_order_acquire);

        if(current_head==next_tail){
            return false;
        }

        new (&buffer[current_tail]) T(value);

        // buffer[current_tail] = value;
        
        tail.store(next_tail, std::memory_order_release);
        return true;
    }

    bool pop(T& out){

        uint64_t current_head = head.load(std::memory_order_relaxed);
        //memory barriers
        uint64_t current_tail = tail.load(std::memory_order_acquire);         

        if(current_head==current_tail){return false;}

        T* obj = ptr(current_head);

        out = *obj;

        obj->~T();
        
        uint64_t next_head = (current_head+1) & MASK;
        
        head.store(next_head, std::memory_order_release);
        return true;
    }

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

    ~RingBuffer() {
        uint64_t h = head.load(std::memory_order_relaxed);
        uint64_t t = tail.load(std::memory_order_relaxed);

        while(h!=t){
            ptr(h)->~T();
            h=(h+1 )& MASK;
        }
    }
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
    uint64_t order;
    uint32_t symbol;
    int64_t price;
    uint32_t quantity;
    Side side;
    OrderType order_type;
};

struct CancelOrderMessage{
    uint64_t order_id;
    uint32_t symbol;
};

struct ModifyOrderMessage{
    uint64_t order;
    uint32_t symbol;
    int64_t price;
    uint32_t quantity;
};

struct OrderMessage{
    MessageType type;
    union{
        NewOrderMessage new_order;
        CancelOrderMessage cancel_order;
        ModifyOrderMessage modify_order;   
    };

    OrderMessage() {};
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

void simulate_gateway(RingBuffer<OrderMessage,1024>& rb)
{
    uint64_t order_no = 0;
    int64_t cancel = 0;
    int64_t price = 500;

    uint32_t symbol = 1001;
    uint32_t quantity = 100;

    for(int i = 0; i < 200; i++)
    {
        order_no++;
        cancel++;
        price++;

        OrderMessage msg;

        if(cancel % 10 == 0)
        {
            msg.type = MessageType::CancelOrder;

            msg.cancel_order = {
                order_no,
                symbol
            };
        }
        else
        {
            msg.type = MessageType::NewOrder;

            msg.new_order = {
                order_no,
                symbol,
                price,
                quantity,
                Side::Buy,
                OrderType::Limit
            };
        }

        while(!rb.push(msg))
        {
            // buffer full
        }
    }
}

void simulate_matching_engine(RingBuffer<OrderMessage,1024>& rb)
{
    OrderMessage msg;

    while(rb.pop(msg))
    {
        switch(msg.type)
        {
            case MessageType::NewOrder:
            {
                const auto& order = msg.new_order;

                std::cout
                    << "[NEW] "
                    << "OrderId=" << order.order
                    << " Symbol=" << order.symbol
                    << " Price=" << order.price
                    << " Qty=" << order.quantity
                    << "\n";

                break;
            }

            case MessageType::CancelOrder:
            {
                const auto& cancel = msg.cancel_order;

                std::cout
                    << "[CANCEL] "
                    << "OrderId=" << cancel.order_id
                    << " Symbol=" << cancel.symbol
                    << "\n";

                break;
            }

            case MessageType::ModifyOrder:
            {
                const auto& modify = msg.modify_order;

                std::cout
                    << "[MODIFY] "
                    << "OrderId=" << modify.order
                    << " Symbol=" << modify.symbol
                    << " Price=" << modify.price
                    << " Qty=" << modify.quantity
                    << "\n";

                break;
            }
        }
    }
}

int main(){
    std::cout << sizeof(Order) << "\n";
    RingBuffer<OrderMessage,1024> rb; // rb is not constructed cause the default constructor is deleted becasue of the union in the messagetype struct

    simulate_gateway(rb);

    simulate_matching_engine(rb);
}