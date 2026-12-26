#pragma once

#include "bump_allocator.hpp"
#include "implicit_allocator.hpp"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <memory>

enum class AllocatorType {
    Bump,
    Implicit
};

enum class DataType {
    Int,
    Float,
    Double,
    Char
};

struct AllocationRecord {
    void* address;
    DataType type;
    std::size_t count;
    std::size_t element_size;
};

class AllocatorCLI {
public:
    void run();

private:
    AllocatorType allocator_type_ = AllocatorType::Bump;

    std::size_t capacity_ = 0;

    // Owns the backing memory.
    std::unique_ptr<void, void(*)(void*)> memory_{
        nullptr, [](void* ptr) { ::operator delete(ptr); }
    };

    std::unique_ptr<BumpAllocator> bump_;
    std::unique_ptr<ImplicitFreeListAllocator> implicit_;

    // Stores named allocations.
    std::unordered_map<std::string, AllocationRecord> allocations_;

    void initialize();
    void command_loop();
    void print_help() const;

    void create_array(
        const std::string& name,
        const std::string& type,
        std::size_t count
    );

    void set_value(
        const std::string& name,
        std::size_t index,
        const std::string& value
    );

    void get_value(
        const std::string& name,
        std::size_t index
    );

    void display_array(const std::string& name);
    void delete_array(const std::string& name);
    void list_allocations() const;
    void print_stats() const;
    void reset();

    void* allocate_memory(
        std::size_t size,
        std::size_t alignment
    );
};