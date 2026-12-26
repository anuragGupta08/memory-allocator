#include "implicit_allocator.hpp"

#include <iostream>
#include <cassert>
#include <new>
#include <vector>
#include <random>
#include <cmath>
#include <cstring>

void test_basic_implicit_allocation() {
	
	constexpr std::size_t capacity = 1024;

	void* memory = ::operator new(capacity);
	{
		ImplicitFreeListAllocator allocator(memory, capacity);

		void* a = allocator.allocate(100);
		void* b = allocator.allocate(200);
		void* c = allocator.allocate(300);

		assert(a != nullptr);
		assert(b != nullptr);
		assert(c != nullptr);

		allocator.deallocate(b);

		void* d = allocator.allocate(150);

		assert(d == b);

		std::cout << "Basic allocation test passed\n";
	}
	::operator delete(memory);
}

void test_forward_coalescing() {

	constexpr std::size_t capacity = 576;

	void* memory = ::operator new(capacity);

	{
		ImplicitFreeListAllocator allocator(
			memory, capacity
		);

		void* a = allocator.allocate(128);
		void* b = allocator.allocate(128);
		void* c = allocator.allocate(128);
		void* d = allocator.allocate(128);

		allocator.deallocate(c);
		allocator.deallocate(b);

		void* e = allocator.allocate(200);

		assert(e != nullptr);
		assert(e == b);

		std::cout << "Forward coalescing passed\n";
	}

	::operator delete(memory);
}

void test_bidirectional_coalescing() {
	constexpr std::size_t capacity =
		4 * (sizeof(BlockHeader) + 128);

	void* memory = ::operator new(capacity);

	{
		ImplicitFreeListAllocator allocator(memory, capacity);

		void* a = allocator.allocate(128);
		void* b = allocator.allocate(128);
		void* c = allocator.allocate(128);
		void* d = allocator.allocate(128);

		assert(a != nullptr);
		assert(b != nullptr);
		assert(c != nullptr);
		assert(d != nullptr);

		allocator.deallocate(a);
		allocator.deallocate(c);

		// Both neighbours of b are now free.
		allocator.deallocate(b);

		// Requires merging a, b and c.
		void* e = allocator.allocate(400);

		assert(e != nullptr);
		assert(e == a);

		allocator.deallocate(e);
		allocator.deallocate(d);

		std::cout << "Bidirectional coalescing test passed.\n";
	}

	::operator delete(memory);
}

void test_allocator_stats() {
    constexpr std::size_t capacity = 1024;

    std::cout << "\n---Statistics----\n";

    void* memory = ::operator new(capacity);

    {
        ImplicitFreeListAllocator allocator(memory, capacity);

        void* a = allocator.allocate(100);
        void* b = allocator.allocate(200);
        void* c = allocator.allocate(300);

        assert(a != nullptr);
        assert(b != nullptr);
        assert(c != nullptr);

        // Record peak memory before deallocation
        auto before = allocator.get_stats();

        allocator.deallocate(b);

        AllocatorStats stats = allocator.get_stats();

        // Step 6.1 - Memory accounting
        assert(stats.total_capacity == capacity);
        assert(stats.requested_bytes == 400);
        assert(stats.allocated_bytes >= stats.requested_bytes);

        assert(stats.total_capacity ==
            stats.allocated_bytes +
            stats.free_bytes +
            stats.metadata_bytes +
            stats.unusable_bytes);

        // Step 6.2 - Block accounting
        assert(stats.allocated_blocks == 2);
        assert(stats.free_blocks == 2);
        assert(stats.total_blocks == 4);

        assert(stats.total_blocks ==
            stats.allocated_blocks + stats.free_blocks);

        assert(stats.metadata_bytes ==
            stats.total_blocks * sizeof(BlockHeader));

        assert(stats.largest_free_block >=
            stats.smallest_free_block);

        // Step 6.3 - Internal fragmentation
        assert(stats.internal_fragmentation_bytes ==
            stats.allocated_bytes - stats.requested_bytes);

        assert(stats.internal_fragmentation() >= 0.0);
        assert(stats.internal_fragmentation() < 1.0);

        // Step 6.4 - External fragmentation
        assert(stats.external_fragmentation() > 0.0);
        assert(stats.external_fragmentation() < 1.0);

        // Step 6.5 - Runtime statistics
        assert(stats.total_allocation_requests == 3);
        assert(stats.successful_allocations == 3);
        assert(stats.failed_allocations == 0);
        assert(stats.total_deallocations == 1);

        assert(stats.total_splits == 3);
        assert(stats.total_coalesces == 0);
        assert(stats.blocks_searched == 6);

        assert(stats.average_blocks_searched() == 2.0);

        assert(stats.peak_allocated_bytes ==
            before.allocated_bytes);

        assert(stats.peak_allocated_bytes >
            stats.allocated_bytes);

        // Test failed allocation
        bool failed = false;

        try {
            allocator.allocate(capacity);
        }
        catch (const std::bad_alloc&) {
            failed = true;
        }

        assert(failed);

        stats = allocator.get_stats();

        assert(stats.total_allocation_requests == 4);
        assert(stats.successful_allocations == 3);
        assert(stats.failed_allocations == 1);
        assert(stats.blocks_searched == 10);

        // Print statistics
        std::cout << "Total capacity: "
            << stats.total_capacity << '\n';

        std::cout << "Allocated bytes: "
            << stats.allocated_bytes << '\n';

        std::cout << "Requested bytes: "
            << stats.requested_bytes << '\n';

        std::cout << "Free bytes: "
            << stats.free_bytes << '\n';

        std::cout << "Metadata bytes: "
            << stats.metadata_bytes << '\n';

        std::cout << "Unusable bytes: "
            << stats.unusable_bytes << '\n';

        std::cout << "Largest free block: "
            << stats.largest_free_block << '\n';

        std::cout << "Smallest free block: "
            << stats.smallest_free_block << '\n';

        std::cout << "Internal fragmentation bytes: "
            << stats.internal_fragmentation_bytes << '\n';

        std::cout << "Internal fragmentation: "
            << stats.internal_fragmentation() * 100
            << "%\n";

        std::cout << "External fragmentation: "
            << stats.external_fragmentation() * 100
            << "%\n";

        std::cout << "Utilization: "
            << stats.utilization() * 100 << "%\n";

        std::cout << "Peak allocated bytes: "
            << stats.peak_allocated_bytes << '\n';

        std::cout << "Allocation requests: "
            << stats.total_allocation_requests << '\n';

        std::cout << "Successful allocations: "
            << stats.successful_allocations << '\n';

        std::cout << "Failed allocations: "
            << stats.failed_allocations << '\n';

        std::cout << "Total deallocations: "
            << stats.total_deallocations << '\n';

        std::cout << "Total splits: "
            << stats.total_splits << '\n';

        std::cout << "Total coalesces: "
            << stats.total_coalesces << '\n';

        std::cout << "Blocks searched: "
            << stats.blocks_searched << '\n';

        std::cout << "Average blocks searched: "
            << stats.average_blocks_searched() << '\n';

        // Free remaining allocations
        allocator.deallocate(a);
        allocator.deallocate(c);

        stats = allocator.get_stats();

        // Verify complete heap recovery
        assert(stats.allocated_bytes == 0);
        assert(stats.requested_bytes == 0);
        assert(stats.allocated_blocks == 0);

        assert(stats.total_blocks == 1);
        assert(stats.free_blocks == 1);

        assert(stats.internal_fragmentation() == 0.0);
        assert(stats.external_fragmentation() == 0.0);
        assert(stats.utilization() == 0.0);

        assert(stats.total_deallocations == 3);
        assert(stats.total_coalesces == 3);

        assert(stats.peak_allocated_bytes ==
            before.allocated_bytes);

        // Runtime invariants
        assert(stats.total_allocation_requests ==
            stats.successful_allocations +
            stats.failed_allocations);

        assert(stats.allocated_blocks ==
            stats.successful_allocations -
            stats.total_deallocations);

        assert(stats.total_blocks ==
            1 + stats.total_splits -
            stats.total_coalesces);

        std::cout << "Statistics test passed.\n";
    }

    ::operator delete(memory);
}

void test_heap_validation() {

    constexpr std::size_t capacity = 1024;

    void* memory = ::operator new(capacity);

    {
        ImplicitFreeListAllocator allocator(memory, capacity);

        assert(allocator.validate_heap());

        void* a = allocator.allocate(100);
        assert(allocator.validate_heap());

        void* b = allocator.allocate(200);
        assert(allocator.validate_heap());

        void* c = allocator.allocate(300);
        assert(allocator.validate_heap());

        allocator.deallocate(b);
        assert(allocator.validate_heap());

        void* d = allocator.allocate(150);
        assert(allocator.validate_heap());

        allocator.deallocate(a);
        assert(allocator.validate_heap());

        allocator.deallocate(d);
        assert(allocator.validate_heap());

        allocator.deallocate(c);
        assert(allocator.validate_heap());

        auto stats = allocator.get_stats();

        assert(stats.total_blocks == 1);
        assert(stats.free_blocks == 1);
        assert(stats.allocated_bytes == 0);

        std::cout << "Heap validation test passed.\n";
    }

    ::operator delete(memory);
}

void test_unaligned_capacity() {

    constexpr std::size_t capacity = 1027;

    constexpr std::size_t alignment =
        alignof(std::max_align_t);

    void* memory = ::operator new(capacity);

    {
        ImplicitFreeListAllocator allocator(memory, capacity);

        assert(allocator.validate_heap());

        auto stats = allocator.get_stats();

        assert(stats.unusable_bytes == capacity % alignment);

        void* a = allocator.allocate(100);

        assert(allocator.validate_heap());

        allocator.deallocate(a);

        assert(allocator.validate_heap());

        std::cout << "Unaligned capacity test passed.\n";
    }

    ::operator delete(memory);
}

void test_corrupted_heap() {

    constexpr std::size_t capacity = 1024;

    void* memory = ::operator new(capacity);

    {
        ImplicitFreeListAllocator allocator(memory, capacity);

        assert(allocator.validate_heap());

        auto* header =
            reinterpret_cast<BlockHeader*>(memory);

        const std::size_t original_size = header->size;

        // Corruption 1: Zero-sized block
        header->size = 0;

        assert(!allocator.validate_heap());

        // Corruption 2: Misaligned payload size
        header->size = original_size - 1;

        assert(!allocator.validate_heap());

        // Corruption 3: Block exceeds heap boundary
        header->size = capacity * 2;

        assert(!allocator.validate_heap());

        // Restore original size
        header->size = original_size;

        assert(allocator.validate_heap());

        // Corruption 4: Free block with requested bytes
        header->requested_size = 100;

        assert(!allocator.validate_heap());

        header->requested_size = 0;

        assert(allocator.validate_heap());

        std::cout << "Corrupted heap detection test passed.\n";
    }

    ::operator delete(memory);
}

void test_internal_fragmentation() {

    constexpr std::size_t capacity = 4096;

    constexpr std::size_t alignment =
        alignof(std::max_align_t);

    void* memory = ::operator new(capacity);

    {
        ImplicitFreeListAllocator allocator(memory, capacity);

        std::vector<void*> allocations;

        std::size_t expected_requested = 0;
        std::size_t expected_allocated = 0;

        for (std::size_t size = 1; size <= 32; ++size) {

            void* ptr = allocator.allocate(size);

            allocations.push_back(ptr);

            expected_requested += size;

            std::size_t aligned_size =
                ((size + alignment - 1) / alignment)
                * alignment;

            expected_allocated += aligned_size;

            assert(allocator.validate_heap());
        }

        auto stats = allocator.get_stats();

        assert(stats.requested_bytes == expected_requested);

        assert(stats.allocated_bytes == expected_allocated);

        assert(stats.internal_fragmentation_bytes ==
            expected_allocated - expected_requested);

        std::cout << "\n--- Internal Fragmentation ---\n";

        std::cout << "Requested bytes: "
            << stats.requested_bytes << '\n';

        std::cout << "Allocated bytes: "
            << stats.allocated_bytes << '\n';

        std::cout << "Wasted bytes: "
            << stats.internal_fragmentation_bytes << '\n';

        std::cout << "Internal fragmentation: "
            << stats.internal_fragmentation() * 100
            << "%\n";

        for (void* ptr : allocations) {
            allocator.deallocate(ptr);
        }

        assert(allocator.validate_heap());

        stats = allocator.get_stats();

        assert(stats.internal_fragmentation_bytes == 0);
        assert(stats.total_blocks == 1);

        std::cout << "Internal fragmentation test passed.\n";
    }

    ::operator delete(memory);
}

struct LiveAllocation {
    void* ptr;
    std::size_t size;
    unsigned char pattern;
};

void test_randomized_fragmentation() {

    constexpr std::size_t capacity = 1024 * 1024;
    constexpr std::size_t operations = 10000;

    void* memory = ::operator new(capacity);

    {
        ImplicitFreeListAllocator allocator(memory, capacity);

        std::mt19937 rng(42);

        std::uniform_int_distribution<int>
            operation_dist(1, 100);

        std::uniform_int_distribution<std::size_t>
            size_dist(8, 1024);

        std::uniform_int_distribution<int>
            pattern_dist(1, 255);

        std::vector<LiveAllocation> live_allocations;

        std::cout << "\n--- Randomized Stress Test ---\n";

        for (std::size_t i = 0; i < operations; ++i) {

            bool should_allocate =
                live_allocations.empty() ||
                operation_dist(rng) <= 60;

            if (should_allocate) {

                std::size_t size = size_dist(rng);

                void* ptr = nullptr;

                try {
                    ptr = allocator.allocate(size);
                }
                catch (const std::bad_alloc&) {
                    // Allocation failure is allowed.
                    // The heap must remain valid.
                }

                if (ptr != nullptr) {

                    unsigned char pattern =
                        static_cast<unsigned char>(
                            pattern_dist(rng)
                            );

                    // Fill the requested payload
                    std::memset(ptr, pattern, size);

                    live_allocations.push_back({
                        ptr,
                        size,
                        pattern
                        });
                }
            }
            else {

                std::uniform_int_distribution<std::size_t>
                    index_dist(0, live_allocations.size() - 1);

                std::size_t index = index_dist(rng);

                LiveAllocation allocation =
                    live_allocations[index];

                // Verify that the payload was not corrupted
                const auto* bytes =
                    static_cast<const unsigned char*>(
                        allocation.ptr
                        );

                for (std::size_t j = 0;
                    j < allocation.size;
                    ++j) {

                    assert(bytes[j] == allocation.pattern);
                }

                allocator.deallocate(allocation.ptr);

                // O(1) removal from vector
                live_allocations[index] =
                    live_allocations.back();

                live_allocations.pop_back();
            }

            // Validate after every operation
            assert(allocator.validate_heap());

            // Report statistics periodically
            if ((i + 1) % 1000 == 0) {

                auto stats = allocator.get_stats();

                assert(stats.allocated_blocks ==
                    live_allocations.size());

                std::cout
                    << "Operation: " << i + 1
                    << " | Live: " << live_allocations.size()
                    << " | Internal: "
                    << stats.internal_fragmentation() * 100
                    << "%"
                    << " | External: "
                    << stats.external_fragmentation() * 100
                    << "%"
                    << " | Utilization: "
                    << stats.utilization() * 100
                    << "%"
                    << " | Failed: "
                    << stats.failed_allocations
                    << '\n';
            }
        }

        // Capture statistics before final cleanup
        auto stats = allocator.get_stats();

        std::cout << "\n--- Workload Summary ---\n";

        std::cout << "Peak allocated bytes: "
            << stats.peak_allocated_bytes << '\n';

        std::cout << "Allocation requests: "
            << stats.total_allocation_requests << '\n';

        std::cout << "Successful allocations: "
            << stats.successful_allocations << '\n';

        std::cout << "Failed allocations: "
            << stats.failed_allocations << '\n';

        std::cout << "Total splits: "
            << stats.total_splits << '\n';

        std::cout << "Total coalesces: "
            << stats.total_coalesces << '\n';

        std::cout << "Average blocks searched: "
            << stats.average_blocks_searched() << '\n';

        // Verify and free all remaining allocations
        for (const auto& allocation : live_allocations) {

            const auto* bytes =
                static_cast<const unsigned char*>(
                    allocation.ptr
                    );

            for (std::size_t j = 0;
                j < allocation.size;
                ++j) {

                assert(bytes[j] == allocation.pattern);
            }

            allocator.deallocate(allocation.ptr);

            assert(allocator.validate_heap());
        }

        live_allocations.clear();

        stats = allocator.get_stats();

        // Verify complete heap recovery
        assert(stats.total_blocks == 1);
        assert(stats.free_blocks == 1);
        assert(stats.allocated_blocks == 0);

        assert(stats.allocated_bytes == 0);
        assert(stats.requested_bytes == 0);

        assert(stats.internal_fragmentation() == 0.0);
        assert(stats.external_fragmentation() == 0.0);

        assert(stats.total_splits == stats.total_coalesces);

        assert(stats.successful_allocations ==
            stats.total_deallocations);

        assert(stats.free_bytes ==
            capacity - sizeof(BlockHeader)
            - stats.unusable_bytes);

        assert(allocator.validate_heap());

        std::cout << "Complete heap recovery verified.\n";

        std::cout << "Randomized stress test passed.\n";
    }

    ::operator delete(memory);
}

int main() {
	test_basic_implicit_allocation();
	test_forward_coalescing();
	test_bidirectional_coalescing();
    test_heap_validation();
	test_allocator_stats();
    test_unaligned_capacity();
    test_corrupted_heap();
    test_internal_fragmentation();
    test_randomized_fragmentation();
	std::cout << "\n----------All test passed.---------------\n";
	std::cin.get();
}

