#pragma once

#include <array>
#include <boost/interprocess/creation_tags.hpp>
#include <boost/interprocess/exceptions.hpp>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <print>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <expected>

#include <boost/interprocess/shared_memory_object.hpp>
#include <boost/interprocess/mapped_region.hpp>

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

using f32 = float;
using f64 = double;

struct BookUpdate; // Forward declaring BookUpdate so it cna be using in 'create_shm_area'

namespace Utility {
    // std::unsigned_integral means that this template accepts an unsigned int of
    // any width, i.e. u16, u32, etc.
    template <std::unsigned_integral T, std::size_t N = sizeof(T)>
        struct BigEndian {
            static_assert(N <= sizeof(T));
            std::array<std::byte, N> raw;

            constexpr T get() const {
                T v = 0;
                for (std::size_t i = 0; i < N; ++i)
                    // raw is a byte of all 0s, so we are bitwise ORing which is just
                    // inserting each byte that we come across into the slot, then going
                    // to the next byte
                    v = (v << 8) | static_cast<T>(raw[i]);
                return v;
            }
            // Note that this is just 'operator' with no specified operator after it,
            // so this will give us the conversion without any extra syntax
            constexpr operator T() const {
                return get();
            } // lets you write: u32 p = msg.price; and the conversion happens
              // implicitly
        };

    using be16 = BigEndian<u16>;
    using be32 = BigEndian<u32>;
    using be64 = BigEndian<u64>;
    using be48 = BigEndian<u64, 6>; // ITCH timestamps: 6 bytes

    inline std::chrono::hh_mm_ss<std::chrono::nanoseconds>
        time_ns_to_hhmmss(u64 ns_since_midnight) {
            std::chrono::nanoseconds chrono_ns_since_midnight{ns_since_midnight};
            return std::chrono::hh_mm_ss<std::chrono::nanoseconds>{
                chrono_ns_since_midnight};
        }

    inline std::string status_char_to_str(const char status) {
        switch (status) {
            case 'H': {
                return "Halted";
            }
            case 'P': {
                return "Paused";
            }
            case 'Q': {
                return "Quote only";
            }
            case 'T': {
                return "Trading";
            }
        }

        return ""; // Indicates that we have not received status from the market yet
    }

    namespace bipc = boost::interprocess;
    template<typename T>
        auto init_or_grab_shm_area(T action) -> std::expected<bipc::shared_memory_object, bipc::interprocess_exception> {
            // This function can be called in two different ways:
            // 1. T == bipc::create_only_t -> this means we create the shared memory object
            // 2. T == bipc::read_only_t   -> this means the shm object has already been created and we need to grab it
            const char* shm_region_name = "message_queue";

            // FIXME: When the heck do I call shm_remove on the region???
            if (std::is_same_v<T, bipc::create_only_t>) {
                bipc::shared_memory_object::remove(shm_region_name);
            }

            bipc::shared_memory_object shm;

            if constexpr (std::is_same_v<T, bipc::create_only_t>) {
                try {
                    shm = bipc::shared_memory_object(action, shm_region_name, bipc::read_write);
                    shm.truncate(1000); // FIXME: How big should the region be?
                } catch (bipc::interprocess_exception& e) {
                    return std::unexpected(e);
                }
            } else if constexpr (std::is_same_v<T, bipc::open_only_t>) {
                try {
                    shm = bipc::shared_memory_object(action, shm_region_name, bipc::read_only);
                } catch (bipc::interprocess_exception& e) {
                    return std::unexpected(e);
                }
            }

            return shm;
        }
};
