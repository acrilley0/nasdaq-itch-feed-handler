#include "Book.hpp"
#include "NasdaqITCH.hpp"

void OrderBook::add_order(const Order &order) {
    std::list<Order>& level =
        order.side == Side::BID ? bids_[order.price] : asks_[order.price];
    level.push_back(order);

    order_index_.emplace(order.order_reference_num, std::prev(level.end()));
}

void OrderBook::erase_order_(const u64& order_ref_num) {
    auto iter = order_index_.find(order_ref_num);
    if (iter == order_index_.end()) { return; }

    auto order_idx = iter->second;
    Side side = iter->second->side;
    auto price = iter->second->price;

    if (side == Side::BID) {
        auto price_level_iter = bids_.find(price);
        std::list<Order> orders_at_price_list = price_level_iter->second;
        orders_at_price_list.erase(order_idx);
        if (price_level_iter->second.empty()) bids_.erase(price_level_iter); // If the price level is empty, erase the level
    } else {
        auto price_level_iter = asks_.find(price);
        std::list<Order> orders_at_price = price_level_iter->second;
        orders_at_price.erase(order_idx);
        if (price_level_iter->second.empty()) asks_.erase(price_level_iter); // If the price level is empty, erase the level
    }
}

OrderEvent OrderBook::cancel_or_delete_order(const u8 msg_type, const u64& order_ref_num, const u32& num_shares_to_cancel) {
    auto iter = order_index_.find(order_ref_num);
    if (iter == order_index_.end()) { return ORDER_NOT_FOUND; }

    auto order_idx = iter->second;

    OrderEvent event_type;
    if (NasdaqITCH::MsgType(msg_type) == NasdaqITCH::MsgType::ORDER_CANCEL_MSG) {
        order_idx->num_shares -= num_shares_to_cancel;
        event_type = ORDER_PARTIALLY_CANCELLED;
    } else if (NasdaqITCH::MsgType(msg_type) == NasdaqITCH::MsgType::ORDER_DELETE_MSG) {
        this->erase_order_(order_ref_num);
        event_type = ORDER_DELETED;
    }

    return event_type;
}

[[nodiscard]] OrderEvent OrderBook::execute_order(const u64& order_ref_num, const u32& num_shares_executed) {
    auto iter = order_index_.find(order_ref_num);
    if (iter == order_index_.end()) { return ORDER_NOT_FOUND; } // Order was not found

    iter->second->num_shares -= num_shares_executed;
    if (iter->second->num_shares == 0) {
        this->erase_order_(iter->second->order_reference_num);
        return ORDER_FULLY_EXECUTED;
    }

    return ORDER_PARTIALLY_EXECUTED;
}

void OrderBook::init_security_ref_info(
        const NasdaqITCH::StockDirectoryMsg &stock_dir_msg) {
    std::memcpy(this->sec_ref_info.symbol, stock_dir_msg.stock,
                sizeof(this->sec_ref_info.symbol));
    this->sec_ref_info.stock_locate = stock_dir_msg.stock_locate;
    this->sec_ref_info.market_category = stock_dir_msg.market_category;
    this->sec_ref_info.financial_status_indicator =
        stock_dir_msg.financial_status_indicator;
    this->sec_ref_info.authenticity = stock_dir_msg.authenticity;
    this->sec_ref_info.issue_classification = stock_dir_msg.issue_class;
    std::memcpy(this->sec_ref_info.issue_sub_type, stock_dir_msg.issue_sub_type,
                sizeof(this->sec_ref_info.issue_sub_type));
}

void OrderBook::print_book_curr_state(const u32 seq_num,
                                      BookUpdateType update_type,
                                      const u64 order_reference_num) const {
#ifndef _DEBUG
    if (strncmp(this->symbol.c_str(), "AAPL", 4)) { return; } // FIXME: Just for debugging with one symbol

    std::println("symbol: {}", this->symbol);
    std::println("Current status: {}", this->curr_status);
    std::println("Update Type: {}", print_book_update_type(update_type));
    std::println("Sequence Number: {}", seq_num);
    std::println("----------------------------------------------------");

    if (update_type == SECURITY_DEFINITON) {
        std::println("Stock Locate:               {}",
                     this->sec_ref_info.stock_locate);
        std::println("Market Category:            {}",
                     this->sec_ref_info.market_category);
        std::println("Financial Status Indicator: {}",
                     this->sec_ref_info.financial_status_indicator);
        std::println("Authenticity:               {}",
                     this->sec_ref_info.authenticity);
        std::println("Issue Class:                {}",
                     this->sec_ref_info.issue_classification);
        std::println(
            "Issue Sub Type:             {}\n\n",
            std::string_view(this->sec_ref_info.issue_sub_type,
                             sizeof(this->sec_ref_info.issue_sub_type)));
    } else { // We want to print the bids/asks currently on the book in most cases
        std::println("   BIDS:");
        u32 order_idx = 0;
        for (const auto &[price, orders] : this->bids_) {
            std::println("        [{}]", order_idx);
            for (const Order &order : orders) {
                std::printf("            Order Reference Num:  %ld  ", order.order_reference_num);
                std::printf("        Price:         %d.%d  ", order.price / 1000, order.price % 1000);
                std::printf("        Volume:        %d", order.num_shares);
                std::println("        Time: {:%H:%M:%S}", order.time);
            }
            order_idx++;
        }
        std::println("   ASKS:");
        order_idx = 0;
        for (const auto &[price, orders] : this->asks_) {
            std::println("        [{}]", order_idx);
            for (const Order &order : orders) {
                std::printf("            Order Reference Num:  %ld  ", order.order_reference_num);
                std::printf("        Price:         %d.%d  ", order.price / 1000, order.price % 1000);
                std::printf("        Volume:        %d", order.num_shares);
                std::println("        Time: {:%H:%M:%S}", order.time);
            }
            order_idx++;
        }

        std::printf("\n\n\n");
    }
#endif
}
