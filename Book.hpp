#pragma once

#include "SecurityReference.hpp"
#include "Utils.hpp"
#include <list>
#include <map>
#include <unordered_map>

enum class Side : char {
    NA  = ' ', // When symbols are first defined, the BookUpdate that we produce will not have a side
    BID = 'B',
    ASK = 'S',
};

enum BookUpdateType {
    SECURITY_DEFINITON,
    STOCK_TRADING_ACTION,
    ORDER_ADD,
    ORDER_REPLACE,
    FULL_EXECUTION,
    PARTIAL_EXECUTION,
    CANCELLATION,
    DELETION,
    TRADE,
    CROSS_TRADE,
};

inline std::string print_book_update_type(BookUpdateType update_type) {
    switch (update_type) {
    case SECURITY_DEFINITON:
        return "Security Definition";
    case STOCK_TRADING_ACTION:
        return "Stock Trading Action";
    case ORDER_ADD:
        return "Order Add";
    case ORDER_REPLACE:
        return "Order Replaced";
    case FULL_EXECUTION:
        return "Order Fully Executed";
    case PARTIAL_EXECUTION:
        return "Order Partially Executed";
    case CANCELLATION:
        return "Order Partially Cancelled";
    case DELETION:
        return "Order Deleted";
    case TRADE:
        return "Non-visible Trade";
    default:
        return "Unknown update type";
    }
}

struct Order {
    u32   seq_num;
    u16   stock_locate;
    u64   order_reference_num;
    Side  side;
    u32   price;
    u32   num_shares;
    std::chrono::hh_mm_ss<std::chrono::nanoseconds> time;
};

struct BookUpdate {
    u64  timestamp_ns;
    u64  order_reference_num;
    u64  level_shares;
    u64  running_trade_vol;
    u32  seq_num;
    u32  price;
    u32  shares_changed;
    u32  shares_remaining;
    u16  stock_locate;
    BookUpdateType update_type;
    Side side;
};

namespace NasdaqITCH {
struct StockDirectoryMsg;
struct OrderReplaceMsg;
struct TradeMsg;
} // namespace NasdaqITCH

class OrderBook {
  public:
    std::string symbol;
    u16 stock_locate;
    SecurityReferenceInfo sec_ref_info;
    std::string curr_status;
    u64 running_trade_vol;


    OrderBook(std::string symbol, u16 stock_locate)
        : symbol(symbol), stock_locate(stock_locate), sec_ref_info{},
          curr_status("") {}

    BookUpdate                              add_order(const Order& order);
    [[nodiscard]] std::optional<BookUpdate> execute_order(u64 order_ref_num, u32 seq_num, u64 timestamp_ns, u32 num_shares_executed);
    std::optional<BookUpdate>               cancel_or_delete_order(u8 msg_type, u32 seq_num, u64 timestamp_ns, u64 order_ref_num, u32 num_shares_to_cancel);
    std::optional<BookUpdate>               replace_order(u32 seq_num, const NasdaqITCH::OrderReplaceMsg& order_replace_msg);
    BookUpdate                              process_trade(u32 seq_num, const NasdaqITCH::TradeMsg& trade_msg);

    BookUpdate init_security_ref_info(u32 seq_num, const NasdaqITCH::StockDirectoryMsg &stock_dir_msg);
    void       print_book_curr_state(const BookUpdate& book_update) const;

  private:
    std::map<u32, std::list<Order>, std::greater<u32>> bids_;
    std::map<u32, std::list<Order>, std::less<u32>> asks_;
    std::unordered_map<u64, std::list<Order>::iterator> order_index_;

    void erase_order_(const u64 order_ref_num);
};
