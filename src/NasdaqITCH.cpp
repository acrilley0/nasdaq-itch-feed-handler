#include <optional>
#include <print>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#include "Book.hpp"
#include "NasdaqITCH.hpp"
#include "Utils.hpp"

int main() {
    const char *FILEPATH = "./01302019.NASDAQ_ITCH50";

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

    char *const base =
        (char *)mmap(nullptr, file_info.st_size, PROT_READ, MAP_SHARED, fd, 0);
    const char *map = base;
    if (map == MAP_FAILED) {
        perror("Failed to bring file into memory");
        close(fd);
        return 1;
    }

    std::unordered_map<u32, OrderBook> books;
    const char* const end = base + file_info.st_size;

    auto shm_obj = Utility::init_or_grab_shm_area(bipc::create_only); // removes any old segment, creates a fresh one
    if (!shm_obj) {
        std::println(stderr, "Failed to create shm: {}", shm_obj.error().what());
        return 1;
    }
    bipc::mapped_region shm_region(*shm_obj, bipc::read_write);
    Ring* ring = std::construct_at(static_cast<Ring*>(shm_region.get_address()));

    u32 seq_num = 0;
    while (true) {
        std::string_view size_str_view(map, 2);
        u16 msg_size = 0;
        std::memcpy(&msg_size, size_str_view.data(), sizeof(u16));
        msg_size = std::byteswap(msg_size);

        // If the new messages size would cause us to read past the end of the file, we are done
        if (msg_size == 0 || end - map - 2 < msg_size) {
            break;
        }

        ++seq_num;
        const auto msg_type = static_cast<NasdaqITCH::MsgType>(map[2]);
        std::string_view msg(map + 2, msg_size);
        switch (msg_type) {
        case NasdaqITCH::MsgType::SYSTEM_EVENT_MSG: {
            assert(msg_size == 12);
            NasdaqITCH::process_msg<NasdaqITCH::SystemEventMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        case NasdaqITCH::MsgType::STOCK_TRADING_ACTION_MSG: {
            assert(msg_size == 25);
            NasdaqITCH::process_msg<NasdaqITCH::StockTradingActionMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        case NasdaqITCH::MsgType::STOCK_DIRECTORY_MSG: {
            assert(msg_size == 39);
            NasdaqITCH::process_msg<NasdaqITCH::StockDirectoryMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        case NasdaqITCH::MsgType::ADD_ORDER_MSG: {
            assert(msg_size == 36);
            NasdaqITCH::process_msg<NasdaqITCH::AddOrderMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        case NasdaqITCH::MsgType::ORDER_EXECUTED_MSG: {
            assert(msg_size == 31);
            NasdaqITCH::process_msg<NasdaqITCH::OrderExecutedMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        case NasdaqITCH::MsgType::ORDER_CANCEL_MSG: {
            assert(msg_size == 23);
            NasdaqITCH::process_msg<NasdaqITCH::OrderCancelMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        case NasdaqITCH::MsgType::ORDER_DELETE_MSG: {
            assert(msg_size == 19);
            NasdaqITCH::process_msg<NasdaqITCH::OrderDeleteMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        case NasdaqITCH::MsgType::ORDER_REPLACE_MSG: {
            assert(msg_size == 35);
            NasdaqITCH::process_msg<NasdaqITCH::OrderReplaceMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        case NasdaqITCH::MsgType::TRADE_MSG: {
            assert(msg_size == 44);
            NasdaqITCH::process_msg<NasdaqITCH::TradeMsg>(books, ring, msg, msg_size, seq_num);
            break;
        }
        default: {
            break;
        }
        }

        map += msg_size + 2; // Move the pointer forward by the size of the
                             // message that we just processed
    }

    close(fd);

    munmap((void *)base, file_info.st_size);
    return 0;
}

template <typename MsgType>
void NasdaqITCH::process_msg(std::unordered_map<u32, OrderBook> &books,
                             Ring* shm_ring,
                             std::string_view msg, const std::size_t nbytes,
                             const u32 seq_num) {
    MsgType incoming_msg{};
    std::memcpy(&incoming_msg, msg.data(), nbytes);

    if constexpr (std::is_same_v<MsgType, NasdaqITCH::SystemEventMsg>) {
    } else if constexpr (std::is_same_v<MsgType,
                                        NasdaqITCH::StockDirectoryMsg>) {
        auto [it, inserted] = books.try_emplace(incoming_msg.stock_locate, incoming_msg.stock_sym(), incoming_msg.stock_locate);
        OrderBook& book = it->second;
#ifndef NDEBUG
        if (!inserted)
            std::println("Failed to insert book");
#endif
        BookUpdate update = book.init_security_ref_info(seq_num, incoming_msg);
        book.print_book_curr_state(update);
        publish(shm_ring, update);
    } else if constexpr (std::is_same_v<MsgType,
                                        NasdaqITCH::StockTradingActionMsg>) {
        if (!books.count(incoming_msg.stock_locate)) {
            return;
        }

        OrderBook &book = books.at(incoming_msg.stock_locate);
        book.curr_status = status_char_to_str(incoming_msg.trading_state);
    } else if constexpr (std::is_same_v<MsgType, NasdaqITCH::AddOrderMsg>) {
        auto it = books.find(incoming_msg.stock_locate);
        if (it != books.end()) {
            OrderBook &book = it->second;
            BookUpdate update = book.add_order({seq_num, incoming_msg.stock_locate,
                    incoming_msg.order_reference_num,
                    (Side)incoming_msg.buy_sell_indic,
                    incoming_msg.price, incoming_msg.num_shares,
                    time_ns_to_hhmmss(incoming_msg.timestamp)});
            book.print_book_curr_state(update);
        }
    } else if constexpr (std::is_same_v<MsgType,
                                        NasdaqITCH::OrderExecutedMsg>) {
        auto it = books.find(incoming_msg.stock_locate);
        if (it == books.end()) {
            return;
        }

        OrderBook& book = it->second;
        std::optional<BookUpdate> update =
            book.execute_order(incoming_msg.order_reference_num, seq_num, incoming_msg.timestamp, incoming_msg.num_shares_executed);
        if (update == std::nullopt) {
#ifndef NDEBUG
            std::println("Error finding error when attemting to process execution, cancel, or deletion.");
#endif
        } else if (update->update_type == BookUpdateType::FULL_EXECUTION) {
            book.print_book_curr_state(*update);
        } else if (update->update_type == BookUpdateType::PARTIAL_EXECUTION) {
            book.print_book_curr_state(*update);
        }
    } else if constexpr (std::is_same_v<MsgType, NasdaqITCH::OrderCancelMsg> || std::is_same_v<MsgType, NasdaqITCH::OrderDeleteMsg>) {
        auto it = books.find(incoming_msg.stock_locate);
        if (it == books.end()) {
            return;
        }

        OrderBook& book = it->second;
        if constexpr (std::is_same_v<MsgType, NasdaqITCH::OrderCancelMsg>) {
            std::optional<BookUpdate> update = book.cancel_or_delete_order((u8)NasdaqITCH::MsgType::ORDER_CANCEL_MSG, seq_num, incoming_msg.timestamp, incoming_msg.order_reference_num, incoming_msg.num_shares_cancelled);
            if (update == std::nullopt) { return; }
            book.print_book_curr_state(*update);
        } else if constexpr (std::is_same_v<MsgType, NasdaqITCH::OrderDeleteMsg>) {
            std::optional<BookUpdate> update = book.cancel_or_delete_order((u8)NasdaqITCH::MsgType::ORDER_DELETE_MSG, seq_num, incoming_msg.timestamp, incoming_msg.order_reference_num, 0);
            if (update == std::nullopt) { return; }
            book.print_book_curr_state(*update);
        }
    } else if constexpr (std::is_same_v<MsgType, NasdaqITCH::OrderReplaceMsg>) {
        auto it = books.find(incoming_msg.stock_locate);
        if (it == books.end()) {
            return;
        }

        OrderBook& book = it->second;
        std::optional<BookUpdate> update = book.replace_order(seq_num, incoming_msg);
        if (update == std::nullopt) { return; }
        book.print_book_curr_state(*update);
    } else if constexpr (std::is_same_v<MsgType, NasdaqITCH::TradeMsg>) {
        auto it = books.find(incoming_msg.stock_locate);
        if (it == books.end()) {
            return;
        }

        OrderBook& book = it->second;
        std::optional<BookUpdate> update = book.process_trade(seq_num, incoming_msg);
        if (update == std::nullopt) { return; }
        book.print_book_curr_state(*update);
    }
}
