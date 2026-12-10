#pragma once

#include "ShmRing.hpp"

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

struct BookUpdate {
    std::uint64_t  timestamp_ns;
    std::uint64_t  order_reference_num;
    std::uint64_t  level_shares;
    std::uint64_t  running_trade_vol;
    std::uint32_t  seq_num;
    std::uint32_t  price;
    std::uint32_t  shares_changed;
    std::uint32_t  shares_remaining;
    std::uint16_t  stock_locate;
    BookUpdateType update_type;
    Side side;
};
static_assert(sizeof(BookUpdate) == 64);

inline constexpr const char* SHM_NAME = "message_queue";
using Ring = ShmRing<BookUpdate, 1 << 16>;
