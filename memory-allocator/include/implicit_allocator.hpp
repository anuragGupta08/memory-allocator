#pragma once

#include <cstddef>
#include <cstdint>
#include <new>
#include <algorithm>

struct alignas(std::max_align_t) BlockHeader {
    std::size_t size;
    std::size_t requested_size;
    bool allocated;
};

struct AllocatorStats {
    // Memory accounting
    std::size_t total_capacity = 0;
    std::size_t allocated_bytes = 0;
    std::size_t requested_bytes = 0;
    std::size_t free_bytes = 0;
    std::size_t metadata_bytes = 0;
    std::size_t unusable_bytes = 0;

    // Block accounting
    std::size_t total_blocks = 0;
    std::size_t allocated_blocks = 0;
    std::size_t free_blocks = 0;

    // Fragmentation
    std::size_t largest_free_block = 0;
    std::size_t smallest_free_block = 0;
    std::size_t internal_fragmentation_bytes = 0;

    // Runtime statistics
    std::size_t total_allocation_requests = 0;
    std::size_t successful_allocations = 0;
    std::size_t failed_allocations = 0;
    std::size_t total_deallocations = 0;

    std::size_t peak_allocated_bytes = 0;
    std::size_t total_splits = 0;
    std::size_t total_coalesces = 0;
    std::size_t blocks_searched = 0;

    double internal_fragmentation() const {
        if (allocated_bytes == 0)
            return 0.0;

        return static_cast<double>(
            internal_fragmentation_bytes
            ) / allocated_bytes;
    }

    double external_fragmentation() const {
        if (free_bytes == 0)
            return 0.0;

        return 1.0 -
            static_cast<double>(largest_free_block)
            / free_bytes;
    }

    double utilization() const {
        if (total_capacity == 0)
            return 0.0;

        return static_cast<double>(requested_bytes)
            / total_capacity;
    }

    double average_blocks_searched() const {
        if (total_allocation_requests == 0)
            return 0.0;

        return static_cast<double>(blocks_searched)
            / total_allocation_requests;
    }
};

class ImplicitFreeListAllocator {
public:
    ImplicitFreeListAllocator(void* memory, std::size_t capacity);
    ~ImplicitFreeListAllocator();

    ImplicitFreeListAllocator(const ImplicitFreeListAllocator&) = delete;
    ImplicitFreeListAllocator& operator=(const ImplicitFreeListAllocator&) = delete;

    void* allocate(std::size_t size);
    void deallocate(void* ptr);

    AllocatorStats get_stats() const;

    bool validate_heap() const;

private:
    BlockHeader* next_block(BlockHeader* current);
    const BlockHeader* next_block(
        const BlockHeader* current) const;
    void coalesce(BlockHeader* current, BlockHeader* prev);

    AllocatorStats runtime_stats{};

    std::byte* buffer_;
    std::size_t capacity_;
};