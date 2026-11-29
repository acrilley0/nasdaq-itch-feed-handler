#include "Book.hpp"
#include "NasdaqITCH.hpp"
#include <concepts>
#include <execution>

void OrderBook::add_order(const Order& order) {
  if (order.side == Side::BID) {
    bids_[order.price].push_back(order);
  } else if (order.side == Side::ASK) {
    asks_[order.price].push_back(order);
  }

  order_index_[order.order_reference_num].push_back(order);
}

void OrderBook::init_security_ref_info(const NasdaqITCH::StockDirectoryMsg& stock_dir_msg) {
  std::memcpy(this->sec_ref_info.symbol, stock_dir_msg.stock, sizeof(this->sec_ref_info.symbol));
  this->sec_ref_info.stock_locate               = stock_dir_msg.stock_locate;
  this->sec_ref_info.market_category            = stock_dir_msg.market_category;
  this->sec_ref_info.financial_status_indicator = stock_dir_msg.financial_status_indicator;
  this->sec_ref_info.authenticity               = stock_dir_msg.authenticity;
  this->sec_ref_info.issue_classification       = stock_dir_msg.issue_class;
  std::memcpy(this->sec_ref_info.issue_sub_type, stock_dir_msg.issue_sub_type, sizeof(this->sec_ref_info.issue_sub_type));
}

void OrderBook::print_book_curr_state(const u32 seq_num, BookUpdateType update_type) const {
  std::println("symbol: {}", this->symbol);
  std::println("Current status: {}", this->curr_status);
  std::println("Update Type: {}", print_book_update_type(update_type));
  std::println("Sequence Number: {}", seq_num);
  std::println("----------------------------------------------------");

  if (update_type == SECURITY_DEFINITON) {
    std::println("Stock Locate:               {}", this->sec_ref_info.stock_locate);
    std::println("Market Category:            {}", this->sec_ref_info.market_category);
    std::println("Financial Status Indicator: {}", this->sec_ref_info.financial_status_indicator);
    std::println("Authenticity:               {}", this->sec_ref_info.authenticity);
    std::println("Issue Class:                {}", this->sec_ref_info.issue_classification);
    std::println("Issue Sub Type:             {}\n\n", std::string_view(this->sec_ref_info.issue_sub_type, sizeof(this->sec_ref_info.issue_sub_type)));
  } else { // We want to print the bids/asks currently on the book in most cases
    std::println("   BIDS:");
    u32 order_idx = 0;
    for (const auto& [price, orders] : this->bids_) {
      std::println("        [{}]", order_idx);
      for (const Order& order : orders) {
        std::printf("            Stock Locate:  %d  ", order.stock_locate);
        std::printf("        Price:         %d.%d  ", order.price / 1000, order.price % 1000);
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
        std::printf("        Price:         %d.%d  ", order.price / 1000, order.price % 1000);
        std::printf("        Volume:        %d", order.num_shares);
        std::println("        Time: {:%H:%M:%S}", order.time);
      }
      order_idx++;
    }

    std::printf("\n\n\n");
  }
}
