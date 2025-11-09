#include "include/fixed_block_memory_resource.h"
#include "forward_list.hpp"

struct Pet {
    std::string name;
    std::string species;
    int age;

    Pet() : name(""), species(""), age(0) {}
    Pet(std::string n, std::string s, int a)
        : name(std::move(n)), species(std::move(s)), age(a) {}

    friend std::ostream& operator<<(std::ostream& os, const Pet& p) {
        os << p.name << " (" << p.species << ", " << p.age << " лет)";
        return os;
    }
};

template<typename T>
void print_list(ForwardList<T, std::pmr::polymorphic_allocator<T>>& list) {
    std::cout << "Список (размер " << list.size() << "): ";
    for (auto it = list.begin(); it != list.end(); ++it) {
        std::cout << *it << " ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=== Демонстрация ForwardList с кастомным аллокатором ===\n\n";

    // 1. Работа с числами
    std::cout << "--- 1. Работа с числами (int) ---\n";
    FixedBlockMemoryResource memory1(2048);
    std::pmr::polymorphic_allocator<int> alloc_int(&memory1);

    ForwardList<int, std::pmr::polymorphic_allocator<int>> numbers(alloc_int);

    std::cout << "Добавляем числа 10, 20, 30:\n";
    numbers.push_front(10);
    numbers.push_front(20);
    numbers.push_front(30);
    print_list(numbers);

    std::cout << "Первый элемент: " << numbers.front() << "\n";

    std::cout << "Удаляем первый элемент:\n";
    numbers.pop_front();
    print_list(numbers);

    // 2. Работа со структурами
    std::cout << "\n--- 2. Работа со структурами (Pet) ---\n";
    FixedBlockMemoryResource memory2(4096);
    std::pmr::polymorphic_allocator<Pet> alloc_pet(&memory2);

    ForwardList<Pet, std::pmr::polymorphic_allocator<Pet>> pets(alloc_pet);

    std::cout << "Добавляем питомцев:\n";
    pets.push_front(Pet{"Барсик", "кот", 3});
    pets.push_front(Pet{"Шарик", "собака", 5});
    pets.push_front(Pet{"Кеша", "попугай", 2});
    print_list(pets);

    // 3. Итераторы
    std::cout << "\n--- 3. Работа с итераторами ---\n";
    std::cout << "Обход через итератор:\n";
    for (auto it = pets.begin(); it != pets.end(); ++it) {
        std::cout << "  - " << *it << "\n";
    }

    std::cout << "\nОбход через range-based for:\n";
    for (const auto& pet : pets) {
        std::cout << "  - " << pet << "\n";
    }

    // 4. Очистка
    std::cout << "\n--- 4. Очистка списка ---\n";
    std::cout << "До очистки: ";
    print_list(numbers);
    numbers.clear();
    std::cout << "После очистки: ";
    print_list(numbers);

    std::cout << "\n=== Демонстрация завершена ===\n";
    return 0;
}