#include <gtest/gtest.h>
#include "../include/forward_list.hpp"
#include "../include/fixed_block_memory_resource.h"
#include <memory_resource>

class ForwardListTest : public ::testing::Test {
protected:
    void SetUp() override {
        memory_resource = std::make_unique<FixedBlockMemoryResource>(4096);
        allocator = std::make_unique<std::pmr::polymorphic_allocator<int>>(memory_resource.get());
    }

    void TearDown() override {
        allocator.reset();
        memory_resource.reset();
    }

    std::unique_ptr<FixedBlockMemoryResource> memory_resource;
    std::unique_ptr<std::pmr::polymorphic_allocator<int>> allocator;
};

// Тест создания пустого списка
TEST_F(ForwardListTest, EmptyList) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0);
}

// Тест добавления элемента в начало
TEST_F(ForwardListTest, PushFront) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    list.push_front(42);
    
    EXPECT_FALSE(list.empty());
    EXPECT_EQ(list.size(), 1);
    EXPECT_EQ(list.front(), 42);
}

// Тест добавления нескольких элементов
TEST_F(ForwardListTest, MultiplePushFront) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    for (int i = 0; i < 10; ++i) {
        list.push_front(i);
    }
    
    EXPECT_EQ(list.size(), 10);
    EXPECT_EQ(list.front(), 9); // Последний добавленный элемент
}

// Тест удаления элемента
TEST_F(ForwardListTest, PopFront) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    list.push_front(1);
    list.push_front(2);
    list.push_front(3);
    
    EXPECT_EQ(list.size(), 3);
    
    list.pop_front();
    EXPECT_EQ(list.size(), 2);
    EXPECT_EQ(list.front(), 2);
    
    list.pop_front();
    EXPECT_EQ(list.size(), 1);
    EXPECT_EQ(list.front(), 1);
}

// Тест удаления из пустого списка
TEST_F(ForwardListTest, PopFrontEmpty) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    EXPECT_THROW(list.pop_front(), std::logic_error);
}

// Тест доступа к первому элементу пустого списка
TEST_F(ForwardListTest, FrontEmpty) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    EXPECT_THROW(list.front(), std::logic_error);
}

// Тест очистки списка
TEST_F(ForwardListTest, Clear) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    for (int i = 0; i < 5; ++i) {
        list.push_front(i);
    }
    
    EXPECT_EQ(list.size(), 5);
    
    list.clear();
    
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0);
}

// Тест итератора - базовая итерация
TEST_F(ForwardListTest, IteratorBasic) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    list.push_front(3);
    list.push_front(2);
    list.push_front(1);
    
    auto it = list.begin();
    EXPECT_EQ(*it, 1);
    
    ++it;
    EXPECT_EQ(*it, 2);
    
    ++it;
    EXPECT_EQ(*it, 3);
    
    ++it;
    EXPECT_EQ(it, list.end());
}

// Тест итератора - полный обход
TEST_F(ForwardListTest, IteratorFullTraversal) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    // Добавляем элементы 1, 2, 3, 4, 5
    // После каждого push_front элемент становится первым
    list.push_front(1);  // [1]
    list.push_front(2);  // [2, 1]
    list.push_front(3);  // [3, 2, 1]
    list.push_front(4);  // [4, 3, 2, 1]
    list.push_front(5);  // [5, 4, 3, 2, 1]

    // Проверяем, что итератор обходит в правильном порядке
    std::vector<int> actual;
    for (auto it = list.begin(); it != list.end(); ++it) {
        actual.push_back(*it);
    }

    std::vector<int> expected = {5, 4, 3, 2, 1};
    EXPECT_EQ(actual, expected);
}

// Тест range-based for
TEST_F(ForwardListTest, RangeBasedFor) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    list.push_front(3);
    list.push_front(2);
    list.push_front(1);
    
    std::vector<int> values;
    for (const auto& val : list) {
        values.push_back(val);
    }
    
    EXPECT_EQ(values.size(), 3);
    EXPECT_EQ(values[0], 1);
    EXPECT_EQ(values[1], 2);
    EXPECT_EQ(values[2], 3);
}

// Тест конструктора копирования
TEST_F(ForwardListTest, CopyConstructor) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list1(*allocator);
    
    list1.push_front(3);
    list1.push_front(2);
    list1.push_front(1);
    
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list2(list1);
    
    EXPECT_EQ(list2.size(), 3);
    EXPECT_EQ(list2.front(), 1);
    
    // Проверяем, что это копия, а не ссылка
    list1.pop_front();
    EXPECT_EQ(list1.size(), 2);
    EXPECT_EQ(list2.size(), 3);
}

// Тест конструктора перемещения
TEST_F(ForwardListTest, MoveConstructor) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list1(*allocator);
    
    list1.push_front(3);
    list1.push_front(2);
    list1.push_front(1);
    
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list2(std::move(list1));
    
    EXPECT_EQ(list2.size(), 3);
    EXPECT_EQ(list2.front(), 1);
    EXPECT_EQ(list1.size(), 0);
    EXPECT_TRUE(list1.empty());
}

// Тест со сложным типом
struct ComplexType {
    int id;
    double value;
    std::string name;
    
    ComplexType() : id(0), value(0.0), name("") {}
    ComplexType(int i, double v, std::string n) : id(i), value(v), name(std::move(n)) {}
    
    bool operator==(const ComplexType& other) const {
        return id == other.id && value == other.value && name == other.name;
    }
};

TEST_F(ForwardListTest, ComplexTypeSupport) {
    FixedBlockMemoryResource complex_memory(4096);
    std::pmr::polymorphic_allocator<ComplexType> complex_allocator(&complex_memory);
    
    ForwardList<ComplexType, std::pmr::polymorphic_allocator<ComplexType>> list(complex_allocator);
    
    list.push_front(ComplexType{1, 3.14, "first"});
    list.push_front(ComplexType{2, 2.71, "second"});
    list.push_front(ComplexType{3, 1.41, "third"});
    
    EXPECT_EQ(list.size(), 3);
    EXPECT_EQ(list.front().id, 3);
    EXPECT_EQ(list.front().name, "third");
}

// Тест большого количества элементов
TEST_F(ForwardListTest, LargeList) {
    FixedBlockMemoryResource large_memory(65536); // 64KB
    std::pmr::polymorphic_allocator<int> large_allocator(&large_memory);
    
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(large_allocator);
    
    const int count = 1000;
    for (int i = 0; i < count; ++i) {
        list.push_front(i);
    }
    
    EXPECT_EQ(list.size(), count);
    
    // Проверяем корректность через итератор
    int expected = count - 1;
    for (const auto& val : list) {
        EXPECT_EQ(val, expected);
        expected--;
    }
}

// Тест постинкремента итератора
TEST_F(ForwardListTest, IteratorPostIncrement) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    list.push_front(3);
    list.push_front(2);
    list.push_front(1);
    
    auto it = list.begin();
    auto old_it = it++;
    
    EXPECT_EQ(*old_it, 1);
    EXPECT_EQ(*it, 2);
}

// Тест сравнения итераторов
TEST_F(ForwardListTest, IteratorComparison) {
    ForwardList<int, std::pmr::polymorphic_allocator<int>> list(*allocator);
    
    list.push_front(1);
    
    auto it1 = list.begin();
    auto it2 = list.begin();
    auto it3 = list.end();
    
    EXPECT_TRUE(it1 == it2);
    EXPECT_FALSE(it1 == it3);
    EXPECT_TRUE(it1 != it3);
}