#include "implicit_allocator.hpp"
#include <stdexcept>
#include <cstdint>
#include <memory>

ImplicitFreeListAllocator::ImplicitFreeListAllocator(void* memory, std::size_t capacity)
	: buffer_(static_cast<std::byte*>(memory)), capacity_(capacity) {
	if (memory == nullptr || capacity == 0) {
		throw std::invalid_argument("Memory pointer cannot be null and capacity must be greater than zero.");
	}

	constexpr std::size_t alignment = alignof(std::max_align_t);

	if (reinterpret_cast<std::uintptr_t>(buffer_) % alignment != 0) {
		throw std::invalid_argument("Memory pointer is not properly aligned.");
	}

	if (capacity < sizeof(BlockHeader) + alignment) {
		throw std::invalid_argument("Capacity must be at least the size of BlockHeader.");
	}

	std::size_t payload_size = capacity - sizeof(BlockHeader);

	payload_size -= payload_size % alignment;

	auto* initial_block = std::construct_at(reinterpret_cast<BlockHeader*>(buffer_));

	initial_block->size = payload_size;
	initial_block->requested_size = 0;
	initial_block->allocated = false;
}

ImplicitFreeListAllocator::~ImplicitFreeListAllocator() = default;


BlockHeader* ImplicitFreeListAllocator::next_block(BlockHeader* current) {
	return const_cast<BlockHeader*>(static_cast<const ImplicitFreeListAllocator*>(this)->next_block(current));
}

const BlockHeader* ImplicitFreeListAllocator::next_block(
	const BlockHeader* current) const {

	if (current == nullptr) {
		return nullptr;
	}

	constexpr std::size_t header_size = sizeof(BlockHeader);

	std::size_t offset = reinterpret_cast<const std::byte*>(current) - buffer_;

	if (offset > capacity_ || capacity_ - offset < header_size) {
		return nullptr;
	}

	std::size_t remaining = capacity_ - offset - header_size;

	if (current->size > remaining) {
		return nullptr;
	}

	std::size_t next_offset = offset + header_size + current->size;

	if (capacity_ - next_offset < header_size) {
		return nullptr;
	}

	return reinterpret_cast<const BlockHeader*>(buffer_ + next_offset);
}


void* ImplicitFreeListAllocator::allocate(std::size_t size) {
	
	if (size == 0) {
		return nullptr;
	}
	
	++runtime_stats.total_allocation_requests;

	constexpr std::size_t alignment = alignof(std::max_align_t);

	if (size > SIZE_MAX - (alignment - 1)) {
		++runtime_stats.failed_allocations;	
		throw std::bad_alloc();
	}

	const std::size_t requested_size = size;

	size = (size + alignment - 1) & ~(alignment - 1);

	BlockHeader* current = reinterpret_cast<BlockHeader*>(buffer_);

	while (current != nullptr) {
		++runtime_stats.blocks_searched;
		if (!current->allocated && current->size >= size) {
			std::size_t remaining = current->size - size;

			if (remaining >= sizeof(BlockHeader) + alignment) {
				auto* new_address = reinterpret_cast<std::byte*>(current) + sizeof(BlockHeader) + size;
				auto* new_block = std::construct_at(reinterpret_cast<BlockHeader*>(new_address));
				new_block->size = remaining - sizeof(BlockHeader);
				new_block->requested_size = 0;
				new_block->allocated = false;
				current->size = size;
				++runtime_stats.total_splits;
			}
			current->allocated = true;
			current->requested_size = requested_size;
			++runtime_stats.successful_allocations;
			runtime_stats.allocated_bytes += current->size;
			runtime_stats.peak_allocated_bytes = std::max(runtime_stats.peak_allocated_bytes, runtime_stats.allocated_bytes);
			return reinterpret_cast<std::byte*>(current) + sizeof(BlockHeader);
		}
		current = next_block(current);
	}

	++runtime_stats.failed_allocations;

	throw std::bad_alloc{};
}

void ImplicitFreeListAllocator::deallocate(void* ptr) {
	
	if (ptr == nullptr) {
		return;
	}

	BlockHeader* current = reinterpret_cast<BlockHeader*>(buffer_);
	BlockHeader* prev = nullptr;

	while (current != nullptr) {
		
		void* payload = reinterpret_cast<std::byte*>(current) + sizeof(BlockHeader);
		
		if (payload == ptr) {
			if (!current->allocated) {
				throw std::logic_error("Double free detected.");
			}

			runtime_stats.allocated_bytes -= current->size;

			++runtime_stats.total_deallocations;

			current->allocated = false;
			current->requested_size = 0;
			coalesce(current,prev);
			return;
		}

		prev = current;
		current = next_block(current);
	}
	throw std::invalid_argument("Pointer does not belong to this allocator.");
}

void ImplicitFreeListAllocator::coalesce(BlockHeader* current, BlockHeader* prev) {
	
	if (prev != nullptr && !prev->allocated) {
		current = prev;
	}
	
	BlockHeader* next = next_block(current);
	while (next != nullptr && !next->allocated) {
		current->size += sizeof(BlockHeader) + next->size;
		std::destroy_at(next);
		++runtime_stats.total_coalesces;
		next = next_block(current);
	}
}
