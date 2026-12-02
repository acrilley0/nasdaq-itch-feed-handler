#pragma once

#include "SecurityReference.hpp"
#include "Utils.hpp"
#include <list>
#include <map>
#include <unordered_map>

enum class Side : char {
    BID = 'B',
    ASK = 'S',
};

enum BookUpdateType {
    SECURITY_DEFINITON,
    STOCK_TRADING_ACTION,
    ORDER_ADD,
    FULL_EXECUTION,
    PARTIAL_EXECUTION,
    CANCELLATION,
    DELETION,
};

inline std::string print_book_update_type(BookUpdateType update_type) {
    switch (update_type) {
    case SECURITY_DEFINITON:
        return "Security Definition";
    case STOCK_TRADING_ACTION:
        return "Stock Trading Action";
    case ORDER_ADD:
        return "Order Add";
    case FULL_EXECUTION:
        return "Order Fully Executed";
    case PARTIAL_EXECUTION:
        return "Order Partially Executed";
    case CANCELLATION:
        return "Order Partially Cancelled";
    case DELETION:
        return "Order Deleted";
    default:
        return "Unknown update type";
    }
}

struct Order {
    u32 seq_num;
    u16 stock_locate;
    u64 order_reference_num;
    Side side;
    u32 price;
    u32 num_shares;
    std::chrono::hh_mm_ss<std::chrono::nanoseconds> time;
    // timestamp? symbol?
    // Rearrange these fields based on size so we minimize memory gaps?
};

enum OrderEvent {
    ORDER_NOT_FOUND,
    ORDER_FULLY_EXECUTED,
    ORDER_PARTIALLY_EXECUTED,
    ORDER_PARTIALLY_CANCELLED,
    ORDER_DELETED,
};

namespace NasdaqITCH {
struct StockDirectoryMsg;
} // namespace NasdaqITCH

class OrderBook {
  public:
    std::string symbol;
    u16 stock_locate;
    SecurityReferenceInfo sec_ref_info;
    std::string curr_status;

    OrderBook(std::string symbol, u16 stock_locate)
        : symbol(symbol), stock_locate(stock_locate), sec_ref_info{},
          curr_status("") {}

    void                     add_order(const Order& order);
    [[nodiscard]] OrderEvent execute_order(const u64& order_ref_num, const u32& num_shares_executed);
    OrderEvent               cancel_or_delete_order(const u8 msg_type, const u64& order_ref_num, const u32& num_shares_to_cancel);

    void
    init_security_ref_info(const NasdaqITCH::StockDirectoryMsg &stock_dir_msg);
    void print_book_curr_state(const u32 seq_num,
                               BookUpdateType update_type,
                               const u64 order_reference_num) const;

  private:
    std::map<u32, std::list<Order>, std::greater<u32>> bids_;
    std::map<u32, std::list<Order>, std::less<u32>> asks_;
    std::unordered_map<u64, std::list<Order>::iterator> order_index_;

    void       erase_order_(const u64& order_ref_num);
};
