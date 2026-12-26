#include "allocator_cli.hpp"

#include <iostream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <limits>
#include <new>
#include <memory>

void AllocatorCLI::run() {
    initialize();
    print_help();
    command_loop();
}

void AllocatorCLI::initialize() {
    std::cout << "====================================\n";
    std::cout << "      CUSTOM MEMORY ALLOCATOR       \n";
    std::cout << "====================================\n";

    std::cout << "\nSelect allocator:\n";
    std::cout << "1. Bump Allocator\n";
    std::cout << "2. Implicit Free List Allocator\n";

    int choice = 0;

    std::cout << "\nChoice: ";

    if (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
        throw std::invalid_argument("Invalid allocator choice.");
    }

    std::cout << "Enter heap capacity in bytes: ";

    long long requested_capacity = 0;

    if (!(std::cin >> requested_capacity) ||
        requested_capacity <= 0 ||
        static_cast<unsigned long long>(requested_capacity) >
        std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument("Invalid heap capacity.");
    }

    capacity_ = static_cast<std::size_t>(requested_capacity);

    memory_.reset(::operator new(capacity_));

    if (choice == 1) {
        allocator_type_ = AllocatorType::Bump;

        bump_ = std::make_unique<BumpAllocator>(
            memory_.get(), capacity_
        );
    }
    else {
        allocator_type_ = AllocatorType::Implicit;

        implicit_ = std::make_unique<ImplicitFreeListAllocator>(
            memory_.get(), capacity_
        );
    }

    std::cin.ignore(
        std::numeric_limits<std::streamsize>::max(),
        '\n'
    );

    std::cout << "\nAllocator initialized successfully.\n";
}

void* AllocatorCLI::allocate_memory(
    std::size_t size,
    std::size_t alignment
) {
    if (allocator_type_ == AllocatorType::Bump) {
        return bump_->allocate(size, alignment);
    }

    if (alignment > alignof(std::max_align_t)) {
        throw std::invalid_argument(
            "Unsupported alignment."
        );
    }

    return implicit_->allocate(size);
}

void AllocatorCLI::print_help() const {
    std::cout << "\nAvailable commands:\n\n";

    std::cout << "create <name> <type> <count>\n";
    std::cout << "set <name> <index> <value>\n";
    std::cout << "get <name> <index>\n";
    std::cout << "display <name>\n";
    std::cout << "delete <name>\n";
    std::cout << "list\n";
    std::cout << "stats\n";
    std::cout << "reset\n";
    std::cout << "help\n";
    std::cout << "exit\n";

    std::cout << "\nSupported types: int, float, double, char\n";
}

void AllocatorCLI::command_loop() {
    std::string input;

    while (true) {
        std::cout << "\nallocator> ";

        if (!std::getline(std::cin, input)) {
            break;
        }

        std::istringstream stream(input);

        std::string command;
        stream >> command;

        if (command.empty()) {
            continue;
        }

        try {
            if (command == "exit") {
                break;
            }
            else if (command == "help") {
                print_help();
            }
            else if (command == "create") {
                std::string name, type;
                long long count;

                if (!(stream >> name >> type >> count) ||
                    count <= 0 ||
                    static_cast<unsigned long long>(count) >
                    std::numeric_limits<std::size_t>::max()) {
                    throw std::invalid_argument(
                        "Usage: create <name> <type> <count>"
                    );
                }

                create_array(
                    name, type, static_cast<std::size_t>(count)
                );
            }
            else if (command == "set") {
                std::string name, value;
                long long index;

                if (!(stream >> name >> index >> value) ||
                    index < 0 ||
                    static_cast<unsigned long long>(index) >
                    std::numeric_limits<std::size_t>::max()) {
                    throw std::invalid_argument(
                        "Usage: set <name> <index> <value>"
                    );
                }

                set_value(
                    name, static_cast<std::size_t>(index), value
                );
            }
            else if (command == "get") {
                std::string name;
                long long index;

                if (!(stream >> name >> index) ||
                    index < 0 ||
                    static_cast<unsigned long long>(index) >
                    std::numeric_limits<std::size_t>::max()) {
                    throw std::invalid_argument(
                        "Usage: get <name> <index>"
                    );
                }

                get_value(name, static_cast<std::size_t>(index));
            }
            else if (command == "display") {
                std::string name;
                stream >> name;

                display_array(name);
            }
            else if (command == "delete") {
                std::string name;
                stream >> name;

                delete_array(name);
            }
            else if (command == "list") {
                list_allocations();
            }
            else if (command == "stats") {
                print_stats();
            }
            else if (command == "reset") {
                reset();
            }
            else {
                std::cout << "Unknown command.\n";
            }
        }
        catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << '\n';
        }
    }

    std::cout << "Exiting allocator.\n";
}

void AllocatorCLI::create_array(
    const std::string& name,
    const std::string& type,
    std::size_t count
) {
    if (allocations_.contains(name)) {
        throw std::invalid_argument("Array already exists.");
    }

    if (count == 0) {
        throw std::invalid_argument("Array cannot be empty.");
    }

    DataType data_type;
    std::size_t element_size;
    std::size_t alignment;

    if (type == "int") {
        data_type = DataType::Int;
        element_size = sizeof(int);
        alignment = alignof(int);
    }
    else if (type == "float") {
        data_type = DataType::Float;
        element_size = sizeof(float);
        alignment = alignof(float);
    }
    else if (type == "double") {
        data_type = DataType::Double;
        element_size = sizeof(double);
        alignment = alignof(double);
    }
    else if (type == "char") {
        data_type = DataType::Char;
        element_size = sizeof(char);
        alignment = alignof(char);
    }
    else {
        throw std::invalid_argument("Unsupported data type.");
    }

    if (count > std::numeric_limits<std::size_t>::max()
        / element_size) {
        throw std::overflow_error("Array size overflow.");
    }

    std::size_t total_size = count * element_size;

    // Reserve registry entry before consuming allocator memory.
    auto [it, inserted] = allocations_.try_emplace(
        name,
        AllocationRecord{
            nullptr, data_type, count, element_size
        }
    );

    try {
        void* memory = allocate_memory(total_size, alignment);

        switch (data_type) {
        case DataType::Int:
            std::uninitialized_value_construct_n(
                static_cast<int*>(memory), count);
            break;

        case DataType::Float:
            std::uninitialized_value_construct_n(
                static_cast<float*>(memory), count);
            break;

        case DataType::Double:
            std::uninitialized_value_construct_n(
                static_cast<double*>(memory), count);
            break;

        case DataType::Char:
            std::uninitialized_value_construct_n(
                static_cast<char*>(memory), count);
            break;
        }

        it->second.address = memory;
    }
    catch (...) {
        allocations_.erase(it);
        throw;
    }

    std::cout << "Array '" << name << "' created.\n";
    std::cout << "Requested memory: " << total_size
        << " bytes\n";
}

void AllocatorCLI::set_value(
    const std::string& name,
    std::size_t index,
    const std::string& value
) {
    auto it = allocations_.find(name);

    if (it == allocations_.end()) {
        throw std::invalid_argument("Array not found.");
    }

    auto& record = it->second;

    if (index >= record.count) {
        throw std::out_of_range("Index out of bounds.");
    }

    std::size_t parsed = 0;

    switch (record.type) {
    case DataType::Int: {
        int result = std::stoi(value, &parsed);

        if (parsed != value.size())
            throw std::invalid_argument("Invalid integer.");

        static_cast<int*>(record.address)[index] = result;
        break;
    }

    case DataType::Float: {
        float result = std::stof(value, &parsed);

        if (parsed != value.size())
            throw std::invalid_argument("Invalid float.");

        static_cast<float*>(record.address)[index] = result;
        break;
    }

    case DataType::Double: {
        double result = std::stod(value, &parsed);

        if (parsed != value.size())
            throw std::invalid_argument("Invalid double.");

        static_cast<double*>(record.address)[index] = result;
        break;
    }

    case DataType::Char:
        if (value.size() != 1) {
            throw std::invalid_argument(
                "Expected a single character."
            );
        }

        static_cast<char*>(record.address)[index] = value[0];
        break;
    }

    std::cout << name << "[" << index << "] = "
        << value << '\n';
}

void AllocatorCLI::get_value(
    const std::string& name,
    std::size_t index
) {
    auto it = allocations_.find(name);

    if (it == allocations_.end()) {
        throw std::invalid_argument("Array not found.");
    }

    const auto& record = it->second;

    if (index >= record.count) {
        throw std::out_of_range("Index out of bounds.");
    }

    std::cout << name << "[" << index << "] = ";

    switch (record.type) {
    case DataType::Int:
        std::cout << static_cast<int*>(record.address)[index];
        break;

    case DataType::Float:
        std::cout << static_cast<float*>(record.address)[index];
        break;

    case DataType::Double:
        std::cout << static_cast<double*>(record.address)[index];
        break;

    case DataType::Char: {
        char value = static_cast<char*>(record.address)[index];

        if (value == '\0')
            std::cout << "\\0";
        else
            std::cout << value;

        break;
    }
    }

    std::cout << '\n';
}

void AllocatorCLI::display_array(const std::string& name) {
    auto it = allocations_.find(name);

    if (it == allocations_.end()) {
        throw std::invalid_argument("Array not found.");
    }

    const auto& record = it->second;

    std::cout << name << " = [";

    for (std::size_t i = 0; i < record.count; ++i) {
        switch (record.type) {
        case DataType::Int:
            std::cout << static_cast<int*>(record.address)[i];
            break;

        case DataType::Float:
            std::cout << static_cast<float*>(record.address)[i];
            break;

        case DataType::Double:
            std::cout << static_cast<double*>(record.address)[i];
            break;

        case DataType::Char: {
            char value = static_cast<char*>(record.address)[i];

            if (value == '\0')
                std::cout << "\\0";
            else
                std::cout << value;

            break;
        }
        }

        if (i != record.count - 1) {
            std::cout << ", ";
        }
    }

    std::cout << "]\n";
}

void AllocatorCLI::delete_array(const std::string& name) {
    auto it = allocations_.find(name);

    if (it == allocations_.end()) {
        throw std::invalid_argument("Array not found.");
    }

    if (allocator_type_ == AllocatorType::Bump) {
        throw std::logic_error(
            "Bump allocator does not support individual "
            "deallocation. Use reset instead."
        );
    }

    implicit_->deallocate(it->second.address);

    allocations_.erase(it);

    std::cout << "Array '" << name
        << "' deallocated successfully.\n";
}

void AllocatorCLI::print_stats() const {
    std::cout << "\n---------- Memory Statistics ----------\n";

    if (allocator_type_ == AllocatorType::Bump) {
        std::size_t requested = 0;

        for (const auto& [name, record] : allocations_) {
            requested += record.count * record.element_size;
        }

        std::cout << "Allocator: Bump\n";
        std::cout << "Total capacity: " << bump_->capacity() << '\n';
        std::cout << "Used bytes: " << bump_->used() << '\n';
        std::cout << "Requested bytes: " << requested << '\n';
        std::cout << "Remaining bytes: " << bump_->remaining() << '\n';
        std::cout << "Padding bytes: "
            << bump_->used() - requested << '\n';
    }
    else {
        auto stats = implicit_->get_stats();

        std::cout << "Allocator: Implicit Free List\n";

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

        double internal = stats.allocated_bytes == 0
            ? 0.0
            : 100.0 * (stats.allocated_bytes -
                stats.requested_bytes)
            / stats.allocated_bytes;

        double external = stats.free_bytes == 0
            ? 0.0
            : 100.0 * (1.0 -
                static_cast<double>(stats.largest_free_block)
                / stats.free_bytes);

        std::cout << "Internal fragmentation: "
            << internal << "%\n";

        std::cout << "External fragmentation: "
            << external << "%\n";
    }

    std::cout << "Active arrays: "
        << allocations_.size() << '\n';

    std::cout << "---------------------------------------\n";
}

void AllocatorCLI::reset() {
    if (allocator_type_ == AllocatorType::Bump) {
        bump_->reset();
        allocations_.clear();
    }
    else {
        while (!allocations_.empty()) {
            auto it = allocations_.begin();

            implicit_->deallocate(it->second.address);

            allocations_.erase(it);
        }
    }

    std::cout << "All allocations released.\n";
}

void AllocatorCLI::list_allocations() const {
    if (allocations_.empty()) {
        std::cout << "No active allocations.\n";
        return;
    }

    std::cout << std::left
        << std::setw(16) << "Name"
        << std::setw(12) << "Type"
        << std::setw(12) << "Elements"
        << std::setw(12) << "Bytes"
        << "Address\n";

    std::cout << std::string(72, '-') << '\n';

    for (const auto& [name, record] : allocations_) {
        std::string type;

        switch (record.type) {
        case DataType::Int:
            type = "int";
            break;
        case DataType::Float:
            type = "float";
            break;
        case DataType::Double:
            type = "double";
            break;
        case DataType::Char:
            type = "char";
            break;
        }

        std::cout << std::left
            << std::setw(16) << name
            << std::setw(12) << type
            << std::setw(12) << record.count
            << std::setw(12)
            << record.count * record.element_size
            << record.address << '\n';
    }
}