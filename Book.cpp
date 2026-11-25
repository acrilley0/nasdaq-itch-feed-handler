#include "Book.hpp"
#include <execution>

void OrderBook::add_order(const Order& order) {
  if (order.side == Side::BID) {
    bids_[order.price].push_back(order);
  } else if (order.side == Side::ASK) {
    asks_[order.price].push_back(order);
  }

  order_index_[order.order_reference_num].push_back(order);
}

void OrderBook::print_book_curr_state(const u32 seq_num, BookUpdateType update_type) const {
  std::println("symbol: {}", this->symbol);
  std::println("Update Type: {}", print_book_update_type(update_type));
  std::println("Sequence Number: {}", seq_num);
  std::println("   BIDS:");
  u32 order_idx = 0;
  for (const auto& [price, orders] : this->bids_) {
    std::println("        [{}]", order_idx);
    for (const Order& order : orders) {
      std::printf("            Stock Locate:  %d  ", order.stock_locate);
      std::printf("        Price:         %d  ", order.price);
      std::printf("        Volume:        %d", order.num_shares);
      std::println("        Time: {:%H:%M:%S}", order.time);
    }
    order_idx++;
  }
  std::println("   ASKS:");
  order_idx = 0;
  for (const auto& [price, orders] : this->asks_) {
    std::println("        [{}]", order_idx);
    for (const Order& order : orders) {
      std::printf("            Stock Locate:  %d  ", order.stock_locate);
      std::printf("        Price:         %d  ", order.price);
      std::printf("        Volume:        %d", order.num_shares);
      std::println("        Time: {:%H:%M:%S}", order.time);
    }
    order_idx++;
  }

  std::printf("\n\n\n");
}
