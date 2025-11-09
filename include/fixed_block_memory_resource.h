#pragma once

#include <algorithm>
#include <iostream>
#include <memory_resource>

class FixedBlockMemoryResource : public std::pmr::memory_resource {
private:
    struct MemoryBlock {
        std::size_t offset{0};
        std::size_t size{0};
        bool is_free{true};
    };

    size_t buffer_size;
    size_t current_offset;
    char* memory_buffer;
    std::vector<MemoryBlock> used_blocks;

    static void print_allocation(const size_t offset, const size_t size) {
        std::cout << "Allocate: смещение " << offset << ", размер " << size << " байт" << std::endl;
    }
protected:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        std::sort(used_blocks.begin(), used_blocks.end(),
                  [](const MemoryBlock& left, const MemoryBlock& right) {
                      return left.offset < right.offset;
                  });
        
        for (MemoryBlock& block : used_blocks) {
            if (block.is_free && block.size >= bytes) {
                void* ptr = memory_buffer + block.offset;
                size_t space = block.size;

                void* aligned_ptr = std::align(alignment, bytes, ptr, space);

                if (aligned_ptr != nullptr) {
                    block.is_free = false;
                    block.size = bytes;
                    print_allocation(block.offset, bytes);
                    return aligned_ptr;
                }
            }
        }

        size_t allocation_offset = 0;
        bool found = false;

        for (const MemoryBlock& block : used_blocks) {
            if (block.is_free) continue;

            size_t space = block.offset - allocation_offset;

            if (space < bytes) {
                allocation_offset = block.offset + block.size;
                continue;
            }

            void* ptr = memory_buffer + allocation_offset;

            void* aligned_ptr = std::align(alignment, bytes, ptr, space);

            if (aligned_ptr != nullptr) {
                allocation_offset = static_cast<char*>(aligned_ptr) - memory_buffer;
                found = true;
                break;
            }

            allocation_offset = block.offset + block.size;
        }

        if (allocation_offset + bytes >= buffer_size) {
            throw std::bad_alloc();
        }

        if (!found) {
            size_t space = buffer_size - allocation_offset;

            if (space < bytes) {
                throw std::bad_alloc();
            }

            void* ptr = memory_buffer + allocation_offset;

            void* aligned_ptr = std::align(alignment, bytes, ptr, space);

            if (aligned_ptr == nullptr) {
                throw std::bad_alloc();
            }

            allocation_offset = static_cast<char*>(aligned_ptr) - memory_buffer;
        }

        used_blocks.emplace_back(allocation_offset, bytes, false);
        print_allocation(allocation_offset, bytes);
        return memory_buffer + allocation_offset;
    }

    void do_deallocate(void* p, size_t bytes, size_t alignment) override {
        size_t offset = static_cast<char*>(p) - memory_buffer;

        for (MemoryBlock& block : used_blocks) {
            if (block.offset == offset && block.size == bytes) {
                block.is_free = true;
                return;
            }
        }

        std::cerr << "Попытка освободить невыделенный блок!" << std::endl;
    }

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
public:
    explicit FixedBlockMemoryResource(const size_t buffer_size) : buffer_size(buffer_size), current_offset(0), memory_buffer(new char[buffer_size]) {}

    ~FixedBlockMemoryResource() override {
        delete[] memory_buffer;
    }

    FixedBlockMemoryResource(const FixedBlockMemoryResource&) = delete;
    FixedBlockMemoryResource& operator=(const FixedBlockMemoryResource&) = delete;
};