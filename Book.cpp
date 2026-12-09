#include "Book.hpp"
#include "NasdaqITCH.hpp"
#include "Utils.hpp"

BookUpdate OrderBook::add_order(const Order &order) {
    BookUpdate update{};
    std::list<Order>& level =
        order.side == Side::BID ? bids_[order.price] : asks_[order.price];
    level.push_back(order);

    order_index_.emplace(order.order_reference_num, std::prev(level.end()));

    update.update_type         = BookUpdateType::ORDER_ADD;
    update.side                = order.side;
    update.seq_num             = order.seq_num;
    update.stock_locate        = order.stock_locate;
    update.order_reference_num = order.order_reference_num;
    update.price               = order.price;
    update.shares_remaining    = order.num_shares;
    update.timestamp_ns        = order.time.to_duration().count();

    return update;
}

void OrderBook::erase_order_(const u64 order_ref_num) {
    auto iter = order_index_.find(order_ref_num);
    if (iter == order_index_.end()) { return; }

    auto order_idx = iter->second;
    Side side = iter->second->side;
    auto price = iter->second->price;

    if (side == Side::BID) {
        auto price_level_iter = bids_.find(price);
        std::list<Order>& orders_at_price_list = price_level_iter->second;
        orders_at_price_list.erase(order_idx);
        if (price_level_iter->second.empty()) bids_.erase(price_level_iter); // If the price level is empty, erase the level
    } else {
        auto price_level_iter = asks_.find(price);
        std::list<Order>& orders_at_price = price_level_iter->second;
        orders_at_price.erase(order_idx);
        if (price_level_iter->second.empty()) asks_.erase(price_level_iter); // If the price level is empty, erase the level
    }

    order_index_.erase(iter);
}

std::optional<BookUpdate> OrderBook::cancel_or_delete_order(u8 msg_type, u32 seq_num, u64 timestamp_ns, u64 order_ref_num, u32 num_shares_to_cancel) {
    auto iter = order_index_.find(order_ref_num);
    if (iter == order_index_.end()) { return std::nullopt; }

    auto order_idx = iter->second;

    BookUpdate update{};
    update.seq_num             = seq_num;
    update.timestamp_ns        = timestamp_ns;
    update.side                = order_idx->side;
    update.stock_locate        = order_idx->stock_locate;
    update.order_reference_num = order_idx->order_reference_num;
    update.price               = order_idx->price;
    update.shares_remaining    = order_idx->num_shares - num_shares_to_cancel;

    if (NasdaqITCH::MsgType(msg_type) == NasdaqITCH::MsgType::ORDER_CANCEL_MSG) {
        order_idx->num_shares -= num_shares_to_cancel;
        update.update_type = BookUpdateType::CANCELLATION;
    } else if (NasdaqITCH::MsgType(msg_type) == NasdaqITCH::MsgType::ORDER_DELETE_MSG) {
        this->erase_order_(order_ref_num);
        update.update_type = BookUpdateType::DELETION;
    }

    return update;
}

[[nodiscard]] std::optional<BookUpdate> OrderBook::execute_order(u64 order_ref_num, u32 seq_num, u64 timestamp_ns, u32 num_shares_executed) {
    auto iter = order_index_.find(order_ref_num);
    if (iter == order_index_.end()) { return std::nullopt; } // Order was not found

    BookUpdate update{};

    iter->second->num_shares -= num_shares_executed;

    // FIXME: You don't fill in stock_locate or side in the update being created
    update.order_reference_num = order_ref_num;
    update.seq_num             = seq_num;
    update.timestamp_ns        = timestamp_ns;
    update.price               = iter->second->price;
    update.shares_remaining    = iter->second->num_shares;
    update.shares_changed      = num_shares_executed;

    if (iter->second->num_shares == 0) {
        this->erase_order_(iter->second->order_reference_num);
        update.update_type = BookUpdateType::FULL_EXECUTION;
    } else {
        update.update_type = BookUpdateType::PARTIAL_EXECUTION;
    }

    return update;
}

std::optional<BookUpdate> OrderBook::replace_order(u32 seq_num, const NasdaqITCH::OrderReplaceMsg& order_replace_msg) {
    auto iter = order_index_.find(order_replace_msg.orig_order_reference_num);
    if (iter == order_index_.end()) { return std::nullopt; }

    auto orderp = iter->second;
    // Side, Symbol, and Attribution can not be changed by an "Order Replace" event
    Side orig_side = orderp->side;
    this->erase_order_(order_replace_msg.orig_order_reference_num);
    BookUpdate update = this->add_order({
        .seq_num             = seq_num,
        .stock_locate        = order_replace_msg.stock_locate,
        .order_reference_num = order_replace_msg.new_order_reference_num,
        .side                = orig_side,
        .price               = order_replace_msg.price,
        .num_shares          = order_replace_msg.num_shares,
        .time                = time_ns_to_hhmmss(order_replace_msg.timestamp),
    });

    update.update_type = ORDER_REPLACE;

    return update;
}

BookUpdate OrderBook::init_security_ref_info(u32 seq_num, const NasdaqITCH::StockDirectoryMsg &stock_dir_msg) {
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

    return {
        .timestamp_ns        = stock_dir_msg.timestamp,
        .order_reference_num = 0,
        .level_shares        = 0,
        .running_trade_vol   = 0,
        .seq_num             = seq_num,
        .price               = 0,
        .shares_changed      = 0,
        .shares_remaining    = 0,
        .stock_locate        = stock_dir_msg.stock_locate,
        .update_type         = BookUpdateType::SECURITY_DEFINITON,
        .side                = Side::NA,
    };
}


BookUpdate OrderBook::process_trade(u32 seq_num, const NasdaqITCH::TradeMsg& trade_msg) {
    this->running_trade_vol += trade_msg.num_shares;

    return {
        .timestamp_ns        = trade_msg.timestamp,
        .order_reference_num = trade_msg.order_reference_num,
        .level_shares        = 0,
        .running_trade_vol   = this->running_trade_vol,
        .seq_num             = seq_num,
        .price               = trade_msg.price,
        .shares_changed      = trade_msg.num_shares,
        .shares_remaining    = 0,
        .stock_locate        = trade_msg.stock_locate,
        .update_type         = BookUpdateType::TRADE,
        .side                = (Side)trade_msg.buy_sell_indic,
    };
}

void OrderBook::print_book_curr_state(const BookUpdate& book_update) const {
#ifndef NDEBUG
    if (strncmp(this->symbol.c_str(), "AAPL", 4)) { return; } // FIXME: Just for debugging with one symbol

    std::println("symbol: {}", this->symbol);
    std::println("Current status: {}", this->curr_status);
    std::println("Trade Volume: {}", this->running_trade_vol);
    std::println("Update Type: {}", print_book_update_type(book_update.update_type));
    std::println("Sequence Number: {}", book_update.seq_num);
    std::println("----------------------------------------------------");

    if (book_update.update_type == SECURITY_DEFINITON) {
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
        if (book_update.update_type == ORDER_ADD) {
            std::println("DESCRIPTION: order with reference number {} was added to the book", book_update.order_reference_num);
        } else if (book_update.update_type == PARTIAL_EXECUTION) {
            std::println("DESCRIPTION: order with reference number {} had {} shares executed", book_update.order_reference_num, book_update.shares_changed);
        } else if (book_update.update_type == FULL_EXECUTION) {
            std::println("DESCRIPTION: order with reference number {} was completely executed", book_update.order_reference_num);
        } else if (book_update.update_type == TRADE) {
            std::printf("DESCRIPTION: non-visible order had a trade for %d shares at %u.%04u\n", book_update.shares_changed, book_update.price / 10000, book_update.price % 10000);
        }

        std::println("   BIDS:");
        u32 order_idx = 0;
        for (const auto &[price, orders] : this->bids_) {
            std::println("        [{}]", order_idx);
            for (const Order &order : orders) {
                std::printf("            Order Reference Num:  %ld  ", order.order_reference_num);
                std::printf("        Price:         %u.%04u  ", order.price / 10000, order.price % 10000);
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
                std::printf("        Price:         %u.%04u  ", order.price / 10000, order.price % 10000);
                std::printf("        Volume:        %d", order.num_shares);
                std::println("        Time: {:%H:%M:%S}", order.time);
            }
            order_idx++;
        }

        std::printf("\n\n\n");
    }
#endif
}
