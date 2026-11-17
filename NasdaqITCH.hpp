#include "Utils.hpp"
#include <bit>
#include <cassert>
#include <string_view>

namespace NasdaqITCH {

  struct __attribute__((__packed__)) SystemEventMsg {
    char      msg_type; // 'S'
    u16       stock_locate_be; // Always 0
    u16       tracking_num_be;
    std::byte timestamp_be[6]; // FIXME: This is supposed to be an int
    char      event_code;

    // Member functions to byteswap the fields that need it. Note that
    // The struct is still 12 bytes because of the fields above. These
    // member functions do not make the struct any larger in this case.
    u16 stock_locate() const { return std::byteswap(stock_locate_be); }
    u16 tracking_num() const { return std::byteswap(tracking_num_be); }
    u64 timestamp() const {
      u64 ts = 0;
      std::memcpy(reinterpret_cast<char*>(&ts) + 2, timestamp_be, 6);
      return std::byteswap(ts);
    }
  };
  static_assert(sizeof(SystemEventMsg) == 12);

  struct __attribute__((__packed__)) StockDirectoryMsg {
    char      msg_type; // 'R'
    u16       stock_locate_be;
    u16       tracking_num_be;
    std::byte timestamp_be[6];
    char      stock[8];
    char      market_category;
    char      financial_status_indicator;
    u32       round_lot_size_be;
    char      round_lots_only;
    char      issue_class;
    char      issue_sub_type[2];
    char      authenticity;
    char      short_sale_threshold_indicator;
    char      ipo_flag;
    char      luld_reference_price_tier;
    char      etp_flag;
    u32       etp_leverage_factor_be;
    char      inverse_indicator;

    u16 stock_locate() const { return std::byteswap(stock_locate_be); }
    u16 tracking_num() const { return std::byteswap(tracking_num_be); }
    u64 timestamp() const {
      u64 ts = 0;
      std::memcpy(reinterpret_cast<char*>(&ts) + 2, timestamp_be, 6);
      return std::byteswap(ts);
    }
    u32 round_lot_size() const { return std::byteswap(round_lot_size_be); }
    u32 etp_leverage_factor() const { return std::byteswap(etp_leverage_factor_be); }
  };
  static_assert(sizeof(StockDirectoryMsg) == 39);

  template<typename T>
    void process_msg(std::string_view msg, std::size_t nbytes);
};
