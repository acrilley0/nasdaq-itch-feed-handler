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

  u8 count = 0;
  while (true) {
    std::string_view size_str_view(map, 2);
    u16 msg_size = 0;
    std::memcpy(&msg_size, size_str_view.data(), sizeof(u16));
    msg_size = std::byteswap(msg_size);
    if (!msg_size) { break; }

    const char msg_type = map[2];
    switch (msg_type) {
      case 'S': { // System Event Message
        assert(msg_size == 12);
        std::string_view msg(map + 2, msg_size);
        NasdaqITCH::process_msg<NasdaqITCH::SystemEventMsg>(msg, msg_size);
        break;
      }
      case 'R': { // Stock Directory Message
        assert(msg_size == 39); 
        std::string_view msg(map + 2, msg_size);
        NasdaqITCH::process_msg<NasdaqITCH::StockDirectoryMsg>(msg, msg_size);
        break;
      }
      default:
        std::printf("Unknown message type received: %c\n", msg_type);
        close(fd);
        // FIXME: What else should happen in this case?
        break;
    }

    count++;
    if (count == 2) { break; }

    map += msg_size + 2; // Move the pointer forward by the size of the message that we just processed
    // break; // FIXME: This is temporary so that I only process the first msg right now (which is a System Event Message)
  }


  // THIS ALL WORKS, NEED TO TRANSFER IT TO THE LOOP
  // std::string_view size_str_view(map, 2);
  // u16 value = 0;
  // std::memcpy(&value, size_str_view.data(), sizeof(u16));
  //
  // u16 size = std::byteswap(value);
  // std::println("Size of msg: {}", size);
  //
  // std::string_view stock_locate_bytes(map + 2, 12);
  // NasdaqITCH::StockLocateMsg stock_locate_msg{};
  // std::memcpy(&stock_locate_msg, stock_locate_bytes.data(), sizeof(stock_locate_msg));
  //
  // std::println("Msg Type: {}", stock_locate_msg.msg_type);
  // std::println("Stock Locate: {}", std::byteswap(stock_locate_msg.stock_locate));

  munmap((void *)base, file_info.st_size);
  return 0;
}

template<typename MsgType>
void NasdaqITCH::process_msg(std::string_view msg, std::size_t nbytes) {
  MsgType incoming_msg{};
  std::memcpy(&incoming_msg, msg.data(), nbytes);

  if constexpr (std::is_same_v<MsgType, NasdaqITCH::SystemEventMsg>) {
    std::println("Got a system event msg");
  } else {
    std::println("Different message type");
  }
}
