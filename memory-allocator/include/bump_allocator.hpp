#include <cstddef>
#include <utility>
#include <memory>
#include <vector>

class BumpAllocator {
public:
	// Constructor
	BumpAllocator(void* memory, std::size_t capacity);

	// Destructor
	~BumpAllocator();

	// Disable copying
	BumpAllocator(const BumpAllocator&) = delete;
	BumpAllocator& operator=(const BumpAllocator&) = delete;

	// Allocate memory
	void* allocate(std::size_t size);
	void* allocate(std::size_t size, std::size_t alignment); 

	// Template
	// Allocate an object of type T
	template <typename T>
	T* allocate_object() {
		return static_cast<T*>(allocate(sizeof(T), alignof(T)));
	}

	// Construct an object of type T in-place
	template <typename T, typename... Args>
	T* create(Args&&... args) {
		// Save offset for exception safety
		const std::size_t previous_offset = offset_;

		T* storage = allocate_object<T>();

		T* object = nullptr;

		try {
			object = std::construct_at(
				storage,
				std::forward<Args>(args)...
			);
		}
		catch (...) {
			offset_ = previous_offset;
			throw;
		}

		try {
			destruction_records_.push_back({
				object,
				&destroy_object<T>
				});
		}
		catch (...) {
			std::destroy_at(object);
			offset_ = previous_offset;
			throw;
		}

		return object;
	}

	// Reset interface
	void reset();

	// Capacity interface
	std::size_t capacity() const;

	// Statistics interface
	std::size_t used() const;
	std::size_t remaining() const;

private:

	struct DestructorRecord {
		void* object;
		void(*destroy)(void*) noexcept;
	};

	// Type-specific destructor callback
	template <typename T>
	static void destroy_object(void* object) noexcept {
		std::destroy_at(static_cast<T*>(object));
	};

	std::byte* buffer_;
	std::size_t capacity_;
	std::size_t offset_;

	// Tracks objects in construction order
	std::vector<DestructorRecord> destruction_records_;
};