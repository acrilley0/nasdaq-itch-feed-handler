#pragma once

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
  ORDER_ADD,
};

inline std::string print_book_update_type(BookUpdateType update_type) {
  switch (update_type) {
    case SECURITY_DEFINITON:
      return "Security Definition";
      break;
    case ORDER_ADD:
      return "Order Add";
      break;
    default:
      return "Unknown update type";
  }
}

struct Order {
  u32  seq_num;
  u16  stock_locate;
  u64  order_reference_num;
  Side side;
  u32  price;
  u32  num_shares;
  std::chrono::hh_mm_ss<std::chrono::nanoseconds> time;
  // timestamp? symbol?
  // Rearrange these fields based on size so we minimize memory gaps?
};

class OrderBook {
  public:
    std::string symbol;

    OrderBook(std::string symbol) : symbol(symbol) {}

    void add_order(const Order& order);
    void print_book_curr_state(const u32 seq_num, BookUpdateType update_type) const;

  private:
    std::map<u32, std::list<Order>, std::greater<u32>> bids_;
    std::map<u32, std::list<Order>, std::less<u32>> asks_;
    // std::unordered_map<u32, std::list<Order>::iterator> order_index_;
    std::unordered_map<u64, std::list<Order>> order_index_;
};
