#include <bit>
#include <sys/mman.h>
#include <sys/stat.h>
#include <cstring>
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

  std::println("Flie Size: {}", file_info.st_size);

  const char* map = (char *)mmap(nullptr, file_info.st_size, PROT_READ, MAP_SHARED, fd, 0);
  if (map == MAP_FAILED) {
    perror("Failed to bring file into memory");
    close(fd);
    return 1;
  }

  std::string_view size_str_view(map, 2);
  u16 value = 0;
  std::memcpy(&value, size_str_view.data(), sizeof(u16));
    
  u16 size = std::byteswap(value);
  std::println("Size of msg: {}", size);

  std::string_view stock_locate_bytes(map + 2, 12);
  NasdaqITCH::StockLocateMsg stock_locate_msg{};
  std::memcpy(&stock_locate_msg, stock_locate_bytes.data(), sizeof(stock_locate_msg));

  std::println("Msg Type: {}", stock_locate_msg.msg_type);
  std::println("Stock Locate: {}", std::byteswap(stock_locate_msg.stock_locate));

  return 0;
}
