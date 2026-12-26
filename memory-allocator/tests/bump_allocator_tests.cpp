#include "bump_allocator.hpp"

#include <cassert>
#include <iostream>
#include <new>

void test_basic_allocation() {
	constexpr std::size_t capacity = 1024;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		void* first = allocator.allocate(100);
		assert(first != nullptr);
		assert(allocator.used() == 100);
		assert(allocator.remaining() == capacity - 100);
		void* second = allocator.allocate(200);
		assert(second != nullptr);
		assert(allocator.used() == 300);
		assert(allocator.remaining() == capacity - 300);
		allocator.reset();
		assert(allocator.used() == 0);
		assert(allocator.remaining() == capacity);
	}
	::operator delete(memory);
}

void test_memory_accounting() {
	constexpr std::size_t capacity = 512;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		allocator.allocate(100);
		allocator.allocate(150);
		assert(allocator.used() == 250);
		assert(allocator.remaining() == capacity - 250);
		allocator.reset();
		assert(allocator.used() == 0);
		assert(allocator.remaining() == capacity);
	}
	::operator delete(memory);
}

void test_capacity_exhaustion() {
	constexpr std::size_t capacity = 256;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		allocator.allocate(200);
		try {
			allocator.allocate(100); // This should throw
			assert(false); // Should not reach here
		}
		catch (const std::bad_alloc&) {
			std::cout << "Caught expected std::bad_alloc exception." << std::endl;
		}
		allocator.reset();
		assert(allocator.used() == 0);
		assert(allocator.remaining() == capacity);
	}
	::operator delete(memory);
}

void test_reset_functionality() {
	constexpr std::size_t capacity = 128;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		allocator.allocate(50);
		allocator.reset();
		assert(allocator.used() == 0);
		assert(allocator.remaining() == capacity);
		void* ptr = allocator.allocate(60);
		assert(ptr != nullptr);
		assert(allocator.used() == 60);
		assert(allocator.remaining() == capacity - 60);
	}
	::operator delete(memory);
}

void test_zero_allocation() {
	constexpr std::size_t capacity = 64;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		void* ptr = allocator.allocate(0);
		assert(ptr == nullptr);
		assert(allocator.used() == 0);
		assert(allocator.remaining() == capacity);
	}
	::operator delete(memory);
}

void test_capacity() {
	constexpr std::size_t capacity = 512;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		assert(allocator.capacity() == capacity);
		allocator.allocate(100);
		assert(allocator.capacity() == capacity);
	}
	::operator delete(memory);
}

void test_null_memory() {
	constexpr std::size_t capacity = 1024;

	try {
		BumpAllocator allocator(nullptr, capacity);
		assert(false && "Expected std::invalid_argument exception for null memory pointer.");
	}
	catch (const std::invalid_argument&) {
		std::cout << "Caught expected std::invalid_argument exception." << std::endl;
	}
}

void test_zero_capacity() {
	void* memory = ::operator new(1024);

	try {
		BumpAllocator allocator(memory, 0);
		assert(false && "Expected std::invalid_argument");
	}
	catch (const std::invalid_argument&) {
		std::cout << "Zero capacity test passed.\n";
	}

	::operator delete(memory);
}

void test_full_allocation() {
	constexpr std::size_t capacity = 128;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		void* ptr = allocator.allocate(capacity);
		assert(ptr != nullptr);
		assert(allocator.used() == capacity);
		assert(allocator.remaining() == 0);
		try {
			allocator.allocate(1); // This should throw
			assert(false); // Should not reach here
		}
		catch (const std::bad_alloc&) {
			std::cout << "Caught expected std::bad_alloc exception on full allocation." << std::endl;
		}
	}
	::operator delete(memory);
}

void test_alignment() {
	constexpr std::size_t capacity = 256;

	void* memory = ::operator new(capacity);

	{
		BumpAllocator allocator(memory, capacity);

		void* first = allocator.allocate(1, 1);
		void* second = allocator.allocate(8, 8);
		void* third = allocator.allocate(16, 16);

		assert(reinterpret_cast<std::uintptr_t>(first) % 1 == 0);
		assert(reinterpret_cast<std::uintptr_t>(second) % 8 == 0);
		assert(reinterpret_cast<std::uintptr_t>(third) % 16 == 0);
	}

	::operator delete(memory);
}

void test_invalid_alignment() {
	constexpr std::size_t capacity = 128;
	void* memory = ::operator new(capacity);

	{
		BumpAllocator allocator(memory, capacity);

		for (std::size_t alignment : {0, 3, 6}) {
			try {
				allocator.allocate(8, alignment);
				assert(false && "Expected std::invalid_argument");
			}
			catch (const std::invalid_argument&) {
			}
		}

		assert(allocator.used() == 0);
	}

	::operator delete(memory);
}

void test_padding_accounting() {
	constexpr std::size_t capacity = 64;
	void* memory = ::operator new(capacity);

	{
		BumpAllocator allocator(memory, capacity);

		allocator.allocate(1, 1);
		allocator.allocate(8, 8);

		assert(allocator.used() >= 9);
		assert(allocator.used() <= 16);
		assert(allocator.remaining() == capacity - allocator.used());
	}

	::operator delete(memory);
}

struct Example {
	int x;
	double y;
};

void test_allocate_Object() {
	constexpr std::size_t capacity = 128;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		Example* obj = allocator.allocate_object<Example>();
		assert(obj != nullptr);
		assert(reinterpret_cast<std::uintptr_t>(obj) % alignof(Example) == 0);
		assert(allocator.used() >= sizeof(Example));
	} 
	::operator delete(memory);
}

struct Person {
	int age;
	double salary;

	Person(int a, double s)
		: age(a), salary(s) {
	}
};

void test_create_object() {
	constexpr std::size_t capacity = 128;

	void* memory = ::operator new(capacity);

	{
		BumpAllocator allocator(memory, capacity);

		Person* person = allocator.create<Person>(22, 50000.0);

		assert(person != nullptr);
		assert(person->age == 22);
		assert(person->salary == 50000.0);

		assert(reinterpret_cast<std::uintptr_t>(person)
			% alignof(Person) == 0);

		assert(allocator.used() >= sizeof(Person));

		std::cout << "Age: " << person->age << '\n';
		std::cout << "Salary: " << person->salary << '\n';
	}

	::operator delete(memory);
}



struct A {
	~A() {
		std::cout << "Destructor of A called\n";
	}
};

struct B {
	~B() {
		std::cout << "Destructor of B called\n";
	}
};

struct C {
	~C() {
		std::cout << "Destructor of C called\n";
	}	
};

void test_reset_functionality_with_destructors() {
	constexpr std::size_t capacity = 256;
	void* memory = ::operator new(capacity);
	{
		BumpAllocator allocator(memory, capacity);
		A* a = allocator.create<A>();
		B* b = allocator.create<B>();
		C* c = allocator.create<C>();
		assert(a != nullptr);
		assert(b != nullptr);
		assert(c != nullptr);
		std::cout << "Resetting allocator...\n";
		allocator.reset();
	}
	::operator delete(memory);
}

int main() {
	test_basic_allocation();
	test_memory_accounting();
	test_capacity_exhaustion();
	test_reset_functionality();
	test_zero_allocation();
	test_capacity();
	test_null_memory();
	test_zero_capacity();
	test_full_allocation();
	test_alignment();
	test_invalid_alignment();
	test_padding_accounting();
	test_allocate_Object();
	test_create_object();
	test_reset_functionality_with_destructors();
	std::cout << "All tests passed successfully." << std::endl;
	std::cin.get();
	return 0;
}
