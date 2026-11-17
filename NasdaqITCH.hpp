#include "Utils.hpp"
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

  void parse_system_event_msg(std::string_view msg, const std::size_t nbytes);
};
