#include "Utils.hpp"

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

static_assert(sizeof(BookUpdate) == 64);
