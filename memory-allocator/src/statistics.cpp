#include "implicit_allocator.hpp"
#include <algorithm>

AllocatorStats ImplicitFreeListAllocator::get_stats() const {
	AllocatorStats stats{};

	stats.total_capacity = capacity_;

	const BlockHeader* current = reinterpret_cast<const BlockHeader*>(buffer_);

	while (current != nullptr) {
		++stats.total_blocks;
		stats.metadata_bytes += sizeof(BlockHeader);
		if (current->allocated) {
			++stats.allocated_blocks;
			stats.allocated_bytes += current->size;
			stats.requested_bytes += current->requested_size;
			stats.internal_fragmentation_bytes += current->size - current->requested_size;
		}
		else {
			++stats.free_blocks;
			stats.free_bytes += current->size;
			stats.largest_free_block = std::max(stats.largest_free_block, current->size);
			if (stats.free_blocks == 1) {
				stats.smallest_free_block = current->size;
			}
			else {
				stats.smallest_free_block = std::min(stats.smallest_free_block, current->size);
			}
		}
		current = next_block(current);
	}

	stats.unusable_bytes = stats.total_capacity - (stats.allocated_bytes + stats.free_bytes + stats.metadata_bytes);


	// Persistant runtime statistics 
	stats.total_allocation_requests = runtime_stats.total_allocation_requests;

	stats.total_deallocations = runtime_stats.total_deallocations;

	stats.successful_allocations = runtime_stats.successful_allocations;

	stats.failed_allocations = runtime_stats.failed_allocations;

	stats.peak_allocated_bytes = runtime_stats.peak_allocated_bytes;

	stats.total_splits = runtime_stats.total_splits;

	stats.total_coalesces = runtime_stats.total_coalesces;

	stats.blocks_searched = runtime_stats.blocks_searched;


	return stats;
}
