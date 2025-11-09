#include <gtest/gtest.h>
#include "../include/fixed_block_memory_resource.h"
#include <memory_resource>

class FixedBlockMemoryResourceTest : public ::testing::Test {
protected:
    void SetUp() override {
        memory_resource = std::make_unique<FixedBlockMemoryResource>(1024);
    }

    void TearDown() override {
        memory_resource.reset();
    }

    std::unique_ptr<FixedBlockMemoryResource> memory_resource;
};

// Тест базового выделения памяти
TEST_F(FixedBlockMemoryResourceTest, BasicAllocation) {
    void* ptr = memory_resource->allocate(64, alignof(int));
    ASSERT_NE(ptr, nullptr);
    memory_resource->deallocate(ptr, 64, alignof(int));
}

// Тест множественных выделений
TEST_F(FixedBlockMemoryResourceTest, MultipleAllocations) {
    void* ptr1 = memory_resource->allocate(32, alignof(int));
    void* ptr2 = memory_resource->allocate(32, alignof(int));
    void* ptr3 = memory_resource->allocate(32, alignof(int));

    ASSERT_NE(ptr1, nullptr);
    ASSERT_NE(ptr2, nullptr);
    ASSERT_NE(ptr3, nullptr);

    // Проверяем, что указатели разные
    ASSERT_NE(ptr1, ptr2);
    ASSERT_NE(ptr2, ptr3);
    ASSERT_NE(ptr1, ptr3);

    memory_resource->deallocate(ptr1, 32, alignof(int));
    memory_resource->deallocate(ptr2, 32, alignof(int));
    memory_resource->deallocate(ptr3, 32, alignof(int));
}

// Тест переиспользования освобожденной памяти
TEST_F(FixedBlockMemoryResourceTest, MemoryReuse) {
    // Выделяем блок
    void* ptr1 = memory_resource->allocate(64, alignof(int));
    ASSERT_NE(ptr1, nullptr);

    // Освобождаем
    memory_resource->deallocate(ptr1, 64, alignof(int));

    // Выделяем снова такой же размер
    void* ptr2 = memory_resource->allocate(64, alignof(int));
    ASSERT_NE(ptr2, nullptr);

    // Должны получить тот же адрес (переиспользование)
    EXPECT_EQ(ptr1, ptr2);

    memory_resource->deallocate(ptr2, 64, alignof(int));
}

// Тест выделения с выравниванием
TEST_F(FixedBlockMemoryResourceTest, AlignmentTest) {
    void* ptr1 = memory_resource->allocate(10, 1);
    void* ptr2 = memory_resource->allocate(10, 8);
    void* ptr3 = memory_resource->allocate(10, 16);

    ASSERT_NE(ptr1, nullptr);
    ASSERT_NE(ptr2, nullptr);
    ASSERT_NE(ptr3, nullptr);

    // Проверяем выравнивание
    EXPECT_EQ(reinterpret_cast<uintptr_t>(ptr2) % 8, 0);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(ptr3) % 16, 0);

    memory_resource->deallocate(ptr1, 10, 1);
    memory_resource->deallocate(ptr2, 10, 8);
    memory_resource->deallocate(ptr3, 10, 16);
}

// Тест исчерпания памяти
TEST_F(FixedBlockMemoryResourceTest, OutOfMemory) {
    // Пытаемся выделить больше, чем размер буфера
    EXPECT_THROW({
        void* ptr = memory_resource->allocate(2048, alignof(int));
        (void)ptr; // Подавляем предупреждение о неиспользуемой переменной
    }, std::bad_alloc);
}

// Тест постепенного заполнения буфера
TEST_F(FixedBlockMemoryResourceTest, BufferFilling) {
    std::vector<void*> pointers;

    // Выделяем память блоками по 64 байта
    for (int i = 0; i < 15; ++i) {
        void* ptr = memory_resource->allocate(64, alignof(int));
        ASSERT_NE(ptr, nullptr);
        pointers.push_back(ptr);
    }

    // Следующее выделение должно вызвать исключение
    EXPECT_THROW({
        void* ptr = memory_resource->allocate(64, alignof(int));
        (void)ptr; // Подавляем предупреждение о неиспользуемой переменной
    }, std::bad_alloc);

    // Освобождаем память
    for (void* ptr : pointers) {
        memory_resource->deallocate(ptr, 64, alignof(int));
    }
}

// Тест фрагментации и повторного использования
TEST_F(FixedBlockMemoryResourceTest, FragmentationAndReuse) {
    void* ptr1 = memory_resource->allocate(100, alignof(int));
    void* ptr2 = memory_resource->allocate(100, alignof(int));
    void* ptr3 = memory_resource->allocate(100, alignof(int));

    ASSERT_NE(ptr1, nullptr);
    ASSERT_NE(ptr2, nullptr);
    ASSERT_NE(ptr3, nullptr);

    // Освобождаем средний блок
    memory_resource->deallocate(ptr2, 100, alignof(int));

    // Выделяем блок меньшего размера - должен использовать освобожденный
    void* ptr4 = memory_resource->allocate(50, alignof(int));
    ASSERT_NE(ptr4, nullptr);

    memory_resource->deallocate(ptr1, 100, alignof(int));
    memory_resource->deallocate(ptr3, 100, alignof(int));
    memory_resource->deallocate(ptr4, 50, alignof(int));
}

// Тест сравнения ресурсов
TEST_F(FixedBlockMemoryResourceTest, IsEqual) {
    FixedBlockMemoryResource another_resource(1024);

    EXPECT_TRUE(memory_resource->is_equal(*memory_resource));
    EXPECT_FALSE(memory_resource->is_equal(another_resource));
}

// Тест работы с polymorphic_allocator
TEST_F(FixedBlockMemoryResourceTest, PolymorphicAllocatorIntegration) {
    std::pmr::polymorphic_allocator<int> allocator(memory_resource.get());

    int* ptr = allocator.allocate(10);
    ASSERT_NE(ptr, nullptr);

    // Инициализируем память
    for (int i = 0; i < 10; ++i) {
        std::allocator_traits<std::pmr::polymorphic_allocator<int>>::construct(allocator, ptr + i, i);
    }

    // Проверяем значения
    for (int i = 0; i < 10; ++i) {
        EXPECT_EQ(ptr[i], i);
    }

    // Разрушаем объекты
    for (int i = 0; i < 10; ++i) {
        std::allocator_traits<std::pmr::polymorphic_allocator<int>>::destroy(allocator, ptr + i);
    }

    allocator.deallocate(ptr, 10);
}