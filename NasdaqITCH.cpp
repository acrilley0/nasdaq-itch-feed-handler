#include <cmath>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <print>

#include "NasdaqITCH.hpp"

int main() {
  const char* FILEPATH = "./01302019.NASDAQ_ITCH50";

  int fd = open(FILEPATH, O_RDONLY);
  if (fd == -1) {
    perror("Error opening file descriptor");
    return 1;
  }

  struct stat file_info;
  if (fstat(fd, &file_info) == -1) {
    perror("Error getting file statistics");
    close(fd);
    return 1;
  }

  char* const base = (char *)mmap(nullptr, file_info.st_size, PROT_READ, MAP_SHARED, fd, 0);
  const char* map = base;
  if (map == MAP_FAILED) {
    perror("Failed to bring file into memory");
    close(fd);
    return 1;
  }

  while (true) {
    std::string_view size_str_view(map, 2);
    u16 msg_size = 0;
    std::memcpy(&msg_size, size_str_view.data(), sizeof(u16));
    msg_size = std::byteswap(msg_size);
    if (!msg_size) { break; }

    const auto msg_type = static_cast<NasdaqITCH::MsgType>(map[2]);
    switch (msg_type) {
      case NasdaqITCH::MsgType::SYSTEM_EVENT_MSG: { // System Event Message
        assert(msg_size == 12);
        std::string_view msg(map + 2, msg_size);
        NasdaqITCH::process_msg<NasdaqITCH::SystemEventMsg>(msg, msg_size);
        break;
      }
      case NasdaqITCH::MsgType::STOCK_DIRECTORY_MSG: { // Stock Directory Message
        assert(msg_size == 39); 
        std::string_view msg(map + 2, msg_size);
        NasdaqITCH::process_msg<NasdaqITCH::StockDirectoryMsg>(msg, msg_size);
        break;
      }
      case NasdaqITCH::MsgType::ADD_ORDER_MSG: {
        assert(msg_size == 36);
        std::string_view msg(map + 2, msg_size);
        NasdaqITCH::process_msg<NasdaqITCH::AddOrderMsg>(msg, msg_size);
      }
      default:
#ifndef NDEBUG
        // std::println("Unknown message type received: {}", NasdaqITCH::msg_type_to_string(msg_type));
#endif
        close(fd);
        // FIXME: What else should happen in this case?
        break;
    }

    map += msg_size + 2; // Move the pointer forward by the size of the message that we just processed
    // break; // FIXME: This is temporary so that I only process the first msg right now (which is a System Event Message)
  }

  munmap((void *)base, file_info.st_size);
  return 0;
}

template<typename MsgType>
void NasdaqITCH::process_msg(std::string_view msg, const std::size_t nbytes) {
  MsgType incoming_msg{};
  std::memcpy(&incoming_msg, msg.data(), nbytes);

  if constexpr (std::is_same_v<MsgType, NasdaqITCH::SystemEventMsg>) {
  } else if constexpr (std::is_same_v<MsgType, NasdaqITCH::StockDirectoryMsg>) {
    std::println("MsgType: {}", incoming_msg.msg_type);
    std::println("Stock: {}", incoming_msg.stock_sym());
    std::println("Market Category: {}", incoming_msg.market_category);
    std::println("Issue Class: {}", incoming_msg.issue_class);
    std::println("Inverse Indicator: {}", incoming_msg.inverse_indicator);
    std::println("Tracking Number: {}\n", incoming_msg.tracking_num.get());
    u64 time = incoming_msg.timestamp.get();
    auto hhmmss = time_ns_to_hhmmss(time);
    std::println("{} {} {}\n", hhmmss.hours(), hhmmss.minutes(), hhmmss.seconds());
  } else if constexpr (std::is_same_v<MsgType, NasdaqITCH::AddOrderMsg>) {
    std::println("Stock: {}", incoming_msg.stock);
    std::println("Price: {}", incoming_msg.price.get());
    std::println("Shares: {}", incoming_msg.num_shares.get());
    std::println("Order Ref Num: {}\n", incoming_msg.order_reference_num.get());
  }
}
