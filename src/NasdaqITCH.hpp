#pragma once

#include "Book.hpp"
#include <cassert>
#include <string_view>

using namespace Utility;

namespace NasdaqITCH {

enum class MsgType : char {
    SYSTEM_EVENT_MSG = 'S',
    STOCK_DIRECTORY_MSG = 'R',
    STOCK_TRADING_ACTION_MSG = 'H',
    ADD_ORDER_MSG = 'A',
    ORDER_EXECUTED_MSG = 'E',
    ORDER_CANCEL_MSG = 'X',
    ORDER_DELETE_MSG = 'D',
    ORDER_REPLACE_MSG = 'U',
    TRADE_MSG         = 'P',
};

constexpr std::string_view msg_type_to_string(const MsgType t) {
    switch (t) {
    case MsgType::SYSTEM_EVENT_MSG:
        return "System Event";
    case MsgType::STOCK_DIRECTORY_MSG:
        return "Stock Directory";
    case MsgType::STOCK_TRADING_ACTION_MSG:
        return "Stock Trading Action";
    case MsgType::ADD_ORDER_MSG:
        return "Add Order";
    case MsgType::ORDER_EXECUTED_MSG:
        return "Order Executed";
    case MsgType::ORDER_CANCEL_MSG:
        return "Order Cancelled";
    case MsgType::ORDER_DELETE_MSG:
        return "Order Deleted";
    case MsgType::ORDER_REPLACE_MSG:
        return "Order Replaced";
    case MsgType::TRADE_MSG:
        return "Trade";
    }
    return "Unknown message type received";
}

struct __attribute__((__packed__)) SystemEventMsg {
    char msg_type;     // 'S'
    be16 stock_locate; // Always 0
    be16 tracking_num;
    be48 timestamp;
    char event_code;
};
static_assert(sizeof(SystemEventMsg) == 12);

const u8 SYMBOL_LENGTH = 8;

struct __attribute__((__packed__)) StockDirectoryMsg {
    char msg_type; // 'R'
    be16 stock_locate;
    be16 tracking_num;
    be48 timestamp;
    char stock[SYMBOL_LENGTH];
    char market_category;
    char financial_status_indicator;
    be32 round_lot_size;
    char round_lots_only;
    char issue_class;
    char issue_sub_type[2];
    char authenticity;
    char short_sale_threshold_indicator;
    char ipo_flag;
    char luld_reference_price_tier;
    char etp_flag;
    be32 etp_leverage_factor;
    char inverse_indicator;

    std::string stock_sym() const {
        std::string_view sv(stock, sizeof(stock));
        sv = sv.substr(0, sv.find_last_not_of(' ') + 1);
        return std::string(sv);
    }
};
static_assert(sizeof(StockDirectoryMsg) == 39);

struct __attribute((__packed__)) StockTradingActionMsg {
    char msg_type; // 'H'
    be16 stock_locate;
    be16 tracking_num;
    be48 timestamp;
    char stock[SYMBOL_LENGTH];
    char trading_state;
    u8 reserved; // Currently unused field
    char reason[4];

    std::string stock_sym() const {
        std::string_view sv(stock, sizeof(stock));
        sv = sv.substr(0, sv.find_last_not_of(' ') + 1);
        return std::string(sv);
    }
};
static_assert(sizeof(StockTradingActionMsg) == 25);

struct __attribute__((__packed__)) AddOrderMsg {
    char msg_type; // 'A'
    be16 stock_locate;
    be16 tracking_num;
    be48 timestamp;
    be64 order_reference_num;
    char buy_sell_indic;
    be32 num_shares;
    char stock[SYMBOL_LENGTH];
    be32 price;

    std::string stock_sym() const {
        std::string_view sv(stock, sizeof(stock));
        sv = sv.substr(0, sv.find_last_not_of(' ') + 1);
        return std::string(sv);
    }
};
static_assert(sizeof(AddOrderMsg) == 36);

struct __attribute__((__packed__)) OrderExecutedMsg {
    char msg_type; // 'E'
    be16 stock_locate;
    be16 tracking_num;
    be48 timestamp;
    be64 order_reference_num;
    be32 num_shares_executed;
    be64 match_number;
};
static_assert(sizeof(OrderExecutedMsg) == 31);

struct __attribute__((__packed__)) OrderCancelMsg {
    char msg_type; // 'X'
    be16 stock_locate;
    be16 tracking_num;
    be48 timestamp;
    be64 order_reference_num;
    be32 num_shares_cancelled;
};
static_assert(sizeof(OrderCancelMsg) == 23);

struct __attribute__((__packed__)) OrderDeleteMsg {
    char msg_type; // 'D'
    be16 stock_locate;
    be16 tracking_num;
    be48 timestamp;
    be64 order_reference_num;
};
static_assert(sizeof(OrderDeleteMsg) == 19);

struct __attribute__((__packed__)) OrderReplaceMsg {
    char msg_type; // 'U'
    be16 stock_locate;
    be16 tracking_num;
    be48 timestamp;
    be64 orig_order_reference_num;
    be64 new_order_reference_num;
    be32 num_shares;
    be32 price;
};
static_assert(sizeof(OrderReplaceMsg) == 35);

struct __attribute__((__packed__)) TradeMsg {
    char msg_type; // 'P'
    be16 stock_locate;
    be16 tracking_num;
    be48 timestamp;
    be64 order_reference_num;
    char buy_sell_indic;
    be32 num_shares;
    char stock[SYMBOL_LENGTH];
    be32 price;
    be64 match_number;
};
static_assert(sizeof(TradeMsg) == 44);

template <typename T>
void process_msg(std::unordered_map<u32, OrderBook> &books,
                 Ring* shm_ring,
                 std::string_view msg, const std::size_t nbytes,
                 const u32 seq_num);
}; // namespace NasdaqITCH
