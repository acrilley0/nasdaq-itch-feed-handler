#include "Utils.hpp"

// class NasdaqITCH {
//   public:
//     typedef struct __attribute((packed)) {
//       char msg_type;
//       u16  stock_locate;
//       u16  tracking_num;
//       char timestamp[6]; // FIXME: This is supposed to be an int
//       u8   event_code;
//     } StockLocateMsg;
//
//   private:
// };

namespace NasdaqITCH {

  typedef struct __attribute((packed)) {
    char msg_type; // 'S'
    u16  stock_locate; // Always 0
    u16  tracking_num;
    char timestamp[6]; // FIXME: This is supposed to be an int
    u8   event_code;
  } StockLocateMsg;

};
