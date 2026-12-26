#include "implicit_allocator.hpp"
#include <cstddef>
#include <cstdint>

bool ImplicitFreeListAllocator::validate_heap() const {

	constexpr std::size_t alignment = alignof(std::max_align_t);

	constexpr std::size_t header_size = sizeof(BlockHeader);

	const std::size_t managed_capacity = capacity_ - capacity_ % alignment;

	std::size_t offset = 0;

	std::size_t total_blocks = 0;
	std::size_t allocated_blocks = 0;
	std::size_t allocated_bytes = 0;
	std::size_t free_bytes = 0;
	std::size_t metadata_bytes = 0;

	bool previous_free = false;

	while (offset < managed_capacity) {

		if (managed_capacity - offset < header_size) {
			return false;
		}

		const std::byte* address = buffer_ + offset;

		if (reinterpret_cast<std::uintptr_t>(address) % alignment != 0) {
			return false;
		}

		const BlockHeader* current = reinterpret_cast<const BlockHeader*>(address);

		if (current->size == 0 || current->size % alignment != 0) {
			return false;
		}

		if (current->size > managed_capacity - offset - header_size) {
			return false;
		}

		++total_blocks;
		metadata_bytes += header_size;

		if (current->allocated) {

			if (current->requested_size == 0 ||
				current->requested_size > current->size) {
				return false;
			}

			++allocated_blocks;
			allocated_bytes += current->size;

			previous_free = false;
		}
		else {

			if (current->requested_size != 0) {
				return false;
			}

			if (previous_free) {
				return false;
			}

			free_bytes += current->size;

			previous_free = true;
		}

		offset += header_size + current->size;
	}

	if (offset != managed_capacity) {
		return false;
	}

	if (allocated_bytes + free_bytes + metadata_bytes != managed_capacity) {
		return false;
	}

	if (allocated_bytes != runtime_stats.allocated_bytes) {
		return false;
	}

	if (runtime_stats.total_allocation_requests != runtime_stats.successful_allocations +
		runtime_stats.failed_allocations) {
		return false;
	}

	if (runtime_stats.total_deallocations > runtime_stats.successful_allocations) {
		return false;
	}

	if (allocated_blocks != runtime_stats.successful_allocations - runtime_stats.total_deallocations) {
		return false;
	}

	if (runtime_stats.total_coalesces > runtime_stats.total_splits) {
		return false;
	}

	if (total_blocks != 1 + runtime_stats.total_splits - runtime_stats.total_coalesces) {
		return false;
	}

	if (runtime_stats.peak_allocated_bytes < allocated_bytes) {
		return false;
	}

	return true;
}