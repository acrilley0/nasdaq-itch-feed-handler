#include <boost/interprocess/creation_tags.hpp>
#include <boost/interprocess/detail/os_file_functions.hpp>
#include <boost/interprocess/shared_memory_object.hpp>
#include <cstdio>
#include <print>
#include "../src/Utils.hpp"
#include "../src/BookUpdate.hpp"

constexpr static auto print_usage() -> void {
    std::println("Usage: ./book_api <symbol> [OPTIONS]\n");
    std::println("[OPTIONS]");
    std::println("  --status    the current status of the book.");
}

// TODO: Current idea is to use shm for the book building process to write into,
// then this API that I will define will read from that same shm

auto main(int argc, char** argv) -> int {
    // if (argc < 2) {
    //     print_usage();
    // }

    // const std::string symbol = std::move(argv[1]);
    auto shm_obj = Utility::init_or_grab_shm_area(boost::interprocess::open_only);
    if (!shm_obj.has_value()) {
        std::perror("Failed to grab shm");
        return 1;
    }

    // NOTE: The consumer needs to grab the region with 'read_write' mode because
    // popping nodes from the end of the ring buffer counts as writing because
    // it is changing the state of the buffer
    boost::interprocess::mapped_region region(*shm_obj, boost::interprocess::read_write);
    auto* ringp = static_cast<Ring*>(region.get_address());

    BookUpdate update{};
    while (true) {
        if (ringp->pop(update)) {
            std::println("Sequence Number: {}", update.seq_num);
        }
    }

    return 0;
}
