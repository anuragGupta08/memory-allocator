#include "bump_allocator.hpp"
#include <stdexcept>
#include <cstdint>

std::size_t calculate_padding(std::uintptr_t address, std::size_t alignment) {
	return (alignment - (address % alignment)) % alignment;
}
	
BumpAllocator::BumpAllocator(void* memory, std::size_t capacity)
	: buffer_(static_cast<std::byte*>(memory)), capacity_(capacity), offset_(0) {
	if (memory == nullptr || capacity == 0) {
		throw std::invalid_argument("Memory pointer cannot be null and capacity must be greater than zero.");
	} 
}

BumpAllocator::~BumpAllocator() {
	reset();
};

void* BumpAllocator::allocate(std::size_t size) {
	return allocate(size, 1);
}

void* BumpAllocator::allocate(std::size_t size, std::size_t alignment) {
	if (size == 0) {
		return nullptr;
	}

	if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
		throw std::invalid_argument("Alignment must be a non-zero power of two.");
	}

	std::uintptr_t current_address = reinterpret_cast<std::uintptr_t>(buffer_) + offset_;
	std::size_t padding = calculate_padding(current_address, alignment);
	std::size_t available = capacity_ - offset_;
	std::size_t total_size = size + padding;

	if (padding > available || size > available - padding) {
		throw std::bad_alloc();
	}

	void* ptr = buffer_ + offset_ + padding;
	offset_ += size + padding;
	return ptr;
}

void BumpAllocator::reset() {
	
	while (!destruction_records_.empty()) {
		auto& record = destruction_records_.back();
		record.destroy(record.object);
		destruction_records_.pop_back();
	}
	
	offset_ = 0;
}

std::size_t BumpAllocator::used() const {
	return offset_;
}

std::size_t BumpAllocator::remaining() const {
	return capacity_ - offset_;
}

std::size_t BumpAllocator::capacity() const {
	return capacity_;
}