#include "pch.h"

#include <iostream>
#include <new>
#include <string>
#include <utility>
#include <windows.h>

#include "Array.h"

namespace {

    struct ConsoleUtf8Init {
        ConsoleUtf8Init() { SetConsoleOutputCP(CP_UTF8); }
    } kConsoleUtf8Init;

    // Счётчик живых объектов для проверки вызовов конструкторов и деструкторов
    struct TrackedObject {
        static int alive_count;
        int value;

        explicit TrackedObject(int v = 0) : value(v) { ++alive_count; }

        TrackedObject(const TrackedObject& other) : value(other.value) {
            ++alive_count;
        }

        TrackedObject(TrackedObject&& other) noexcept : value(other.value) {
            ++alive_count;
        }

        TrackedObject& operator=(const TrackedObject& other) {
            value = other.value;
            return *this;
        }
        ~TrackedObject() { --alive_count; }
    };

    int TrackedObject::alive_count = 0;

    // проверка ветки else в MoveConstruct
    struct NoMoveObject {
        int value;

        explicit NoMoveObject(int v = 0) : value(v) {}
        NoMoveObject(const NoMoveObject& other) : value(other.value) {}
        NoMoveObject(NoMoveObject&&) = delete;
        NoMoveObject& operator=(const NoMoveObject&) = default;
        ~NoMoveObject() = default;
    };

    // Крупный объект (1 МБ) для проверки отказа std::malloc -> std::bad_alloc
    struct HugeObject {
        char payload[1024 * 1024];
    };

}  

// Базово что работает

TEST(ArrayBasicTest, AssignmentExample) {
    std::cout << "INFO: Проверка примера из задания (insert, operator[], итератор)\n";

    Array<int> a;
    for (int i = 0; i < 10; ++i) {
        a.insert(i + 1);
    }
    for (int i = 0; i < a.size(); ++i) {
        a[i] *= 2;
    }

    int expected = 2;
    for (auto it = a.iterator(); it.hasNext(); it.next()) {
        SCOPED_TRACE("Ожидаемое значение = " + std::to_string(expected));
        EXPECT_EQ(it.get(), expected) << "Итератор вернул неверный элемент";
        expected += 2;
    }
    EXPECT_EQ(expected, 22) << "Итератор обошёл не все 10 элементов";
}

TEST(ArrayBasicTest, InsertAtBeginningMiddleEnd) {
    std::cout << "INFO: Проверка вставки в начало, середину и конец массива\n";

    Array<int> a(4);
    EXPECT_EQ(a.insert(20), 0) << "Вернул неверный индекс вставки";
    EXPECT_EQ(a.insert(0, 10), 0) << "Вернул неверный индекс вставки";
    EXPECT_EQ(a.insert(2, 40), 2) << "Вернул неверный индекс вставки";
    EXPECT_EQ(a.insert(2, 30), 2) << "Вернул неверный индекс вставки";

    ASSERT_EQ(a.size(), 4) << "Размер массива должен быть 4 после четырёх вставок";
    EXPECT_EQ(a[0], 10) << "Неверное значение по индексу 0";
    EXPECT_EQ(a[1], 20) << "Неверное значение по индексу 1";
    EXPECT_EQ(a[2], 30) << "Неверное значение по индексу 2";
    EXPECT_EQ(a[3], 40) << "Неверное значение по индексу 3";
}

TEST(ArrayBasicTest, CopyMoveAndAssignment) {

    std::cout << "INFO: Проверка копирование, перемещение, copy-and-swap\n";

    Array<std::string> a;
    a.insert("AAA");
    a.insert("BBB");

    // Конструктор копирования
    Array<std::string> copy(a);
    copy[0] = "changed";
    EXPECT_EQ(a[0], "AAA") << "Изменение копии не должно менять исходный массив";
    EXPECT_EQ(copy[0], "changed") << "Копия должна хранить новое значение";

    // Копирующее присваивание copy-and-swap
    Array<std::string> assigned;
    assigned.insert("old_value");
    assigned = a;
    ASSERT_EQ(assigned.size(), 2) << "После копирующего присваивания размер должен быть 2";
    EXPECT_EQ(assigned[0], "AAA");
    EXPECT_EQ(assigned[1], "BBB");

    // Конструктор перемещения
    Array<std::string> moved(std::move(a));
    EXPECT_EQ(a.size(), 0) << "Исходный массив после перемещения должен стать пустым";
    ASSERT_EQ(moved.size(), 2) << "Новый массив после перемещения должен иметь размер 2";
    EXPECT_EQ(moved[0], "AAA");
    EXPECT_EQ(moved[1], "BBB");

    // Перемещающее присваивание copy-and-swap
    Array<std::string> move_assigned;
    move_assigned = std::move(moved);
    EXPECT_EQ(moved.size(), 0) << "Исходный массив после перемещающего присваивания должен быть пуст";
    ASSERT_EQ(move_assigned.size(), 2) << "Целевой массив должен иметь размер 2";
    EXPECT_EQ(move_assigned[1], "BBB");
}

TEST(ArrayBasicTest, RemoveFromBeginningMiddleEnd) {

    std::cout << "INFO: Проверка удаления из начала, середины и конца массива\n";

    Array<int> a;
    for (int i = 0; i < 5; ++i) {
        a.insert(i); // [0, 1, 2, 3, 4]
    }

    a.remove(0); // [1, 2, 3, 4]
    ASSERT_EQ(a.size(), 4) << "Неверный размер после удаления элемента";
    EXPECT_EQ(a[0], 1) << "1 элемент должен сдвинуться на 0 индекс";

    a.remove(1); // [1, 3, 4]
    ASSERT_EQ(a.size(), 3) << "Неверный размер после удаления элемента";
    EXPECT_EQ(a[1], 3) << "3 элемент должен сдвинуться на 1 индекс";

    a.remove(2); // [1, 3]
    ASSERT_EQ(a.size(), 2) << "Неверный размер после удаления элемента";
    EXPECT_EQ(a[0], 1) << "Элемент по индексу 0 не совпадает";
    EXPECT_EQ(a[1], 3) << "Элемент по индексу 1 не совпадает";
}

TEST(ArrayBasicTest, IteratorsAndOperators) {

    std::cout << "INFO: Проверка прямого/обратного итераторов, set(), * и ++\n";

    Array<int> a;
    for (int i = 1; i <= 4; ++i) {
        a.insert(i);
    }

    // Прямой итератор get, set, постфиксный ++
    for (auto it = a.iterator(); it.hasNext(); it++) {
        it.set(it.get() * 10);
    }

    // Обратный константный итератор operator*, префиксный ++
    const Array<int>& const_ref = a;
    int expected = 40;
    for (auto it = const_ref.reverseIterator(); it.hasNext(); ++it) {
        SCOPED_TRACE("Ожидаемое значение обратного итератора = " + std::to_string(expected));
        EXPECT_EQ(*it, expected) << "Обратный итератор вернул неверное значение";
        expected -= 10;
    }
    EXPECT_EQ(expected, 0) << "Обратный итератор обошёл не все 4 элемента";
}

TEST(ArrayBasicTest, RangeBasedFor) {

    std::cout << "INFO: Проверка range-based for - обычный и константный массив\n";

    Array<int> a;
    a.insert(1);
    a.insert(2);
    a.insert(3);

    for (int& x : a) {
        x += 10;
    }

    int sum = 0;
    const Array<int>& const_ref = a;
    for (int x : const_ref) {
        sum += x;
    }
    EXPECT_EQ(sum, 36) << "Сумма после прибавления 10 к 1, 2, 3 должна быть 36";
}

// Пограничные тесты

TEST(ArrayEdgeCasesTest, ZeroInitialCapacity) {
    std::cout << "INFO: Проверка Array(0) и роста буфера с нулевой ёмкости\n";

    Array<int> a(0);
    EXPECT_EQ(a.size(), 0) << "Новый Array(0) должен иметь размер 0";

    a.insert(42);
    a.insert(0, 10);
    ASSERT_EQ(a.size(), 2) << "Массив должен корректно расшириться с capacity == 0";
    EXPECT_EQ(a[0], 10);
    EXPECT_EQ(a[1], 42);
}

TEST(ArrayEdgeCasesTest, EmptyArrayIteratorsAndRangeFor) {

    std::cout << "INFO: Проверка итераторов и range-for на пустом массиве\n";

    Array<int> a;
    EXPECT_FALSE(a.iterator().hasNext()) << "У пустого массива прямой итератор должен вернуть hasNext() == false";
    EXPECT_FALSE(a.reverseIterator().hasNext()) << "У пустого массива обратный итератор должен вернуть hasNext() == false";

    const Array<int>& const_ref = a;
    EXPECT_FALSE(const_ref.iterator().hasNext()) << "Константный прямой итератор пустого массива должен вернуть hasNext() == false";
    EXPECT_FALSE(const_ref.reverseIterator().hasNext()) << "Константный обратный итератор пустого массива должен вернуть hasNext() == false";

    int iterations = 0;
    for (int x : a) {
        (void)x;
        ++iterations;
    }
    EXPECT_EQ(iterations, 0) << "Цикл range-for по пустому массиву должен сделать 0 итераций";
}

TEST(ArrayEdgeCasesTest, SingleElementLifecycle) {

    std::cout << "INFO: Проверка массива из одного элемента (вставка, обход, удаление, повторная вставка)\n";

    Array<std::string> a(1);
    a.insert("only_one");

    ASSERT_EQ(a.size(), 1);
    EXPECT_EQ(a.iterator().get(), "only_one");
    EXPECT_EQ(a.reverseIterator().get(), "only_one");

    a.remove(0);
    EXPECT_EQ(a.size(), 0) << "Размер должен быть 0 после удаления единственного элемента";
    EXPECT_FALSE(a.iterator().hasNext()) << "Итератор должен стать быть после удаления последнего элемента";

    a.insert("reborn");
    ASSERT_EQ(a.size(), 1) << "Повторная вставка в опустошённый массив должна работать";
    EXPECT_EQ(a[0], "reborn");
}

TEST(ArrayEdgeCasesTest, GuaranteedExpansionWithLongStrings) {

    std::cout << "INFO: Проверка многократного расширения с длинными std::string (в обход SSO)\n";

    // Длинные строки > 30 символов обходят SSO и используют кучу
    Array<std::string> a(1);
    const std::string prefix = "very_long_string_to_bypass_small_string_opt_";

    for (int i = 0; i < 30; ++i) {
        a.insert(prefix + std::to_string(i));
    }

    ASSERT_EQ(a.size(), 30) << "Размер должен быть 30 после вставки 30 длинных строк";
    for (int i = 0; i < 30; ++i) {
        SCOPED_TRACE("Проверка строки по индексу i = " + std::to_string(i));
        EXPECT_EQ(a[i], prefix + std::to_string(i))
            << "Строка повреждена после перевыделения буфера";
    }
}

TEST(ArrayEdgeCasesTest, SelfInsertionWithoutReallocation) {

    std::cout << "INFO: Проверка самовставки a.insert(0, a[2]) без расширения буфера\n";

    Array<std::string> a(10);
    a.insert("A");
    a.insert("B");
    a.insert("C");

    a.insert(0, a[2]);

    ASSERT_EQ(a.size(), 4) << "Размер должен стать 4 после insert(0, a[2])";
    EXPECT_EQ(a[0], "C")
        << "Вставленный элемент по индексу 0 должен совпадать с исходным a[2]";
    EXPECT_EQ(a[1], "A")
        << "Исходный a[0] должен сдвинуться на индекс 1";
    EXPECT_EQ(a[2], "B")
        << "Исходный a[1] должен сдвинуться на индекс 2";
    EXPECT_EQ(a[3], "C")
        << "Исходный a[2] должен сдвинуться на индекс 3";
}

TEST(ArrayEdgeCasesTest, SelfInsertionAtSameIndexWithoutReallocation) {

    std::cout << "INFO: Проверка самовставки a.insert(2, a[2]) без расширения буфера\n";

    Array<std::string> a(10);
    a.insert("A");
    a.insert("B");
    a.insert("C");

    a.insert(2, a[2]);

    ASSERT_EQ(a.size(), 4) << "Размер должен стать 4 после insert(2, a[2])";
    EXPECT_EQ(a[2], "C")
        << "Новый элемент по индексу 2 должен совпадать с исходным a[2]";
    EXPECT_EQ(a[3], "C")
        << "Сдвинутый элемент по индексу 3 должен остаться неповреждённым";
}

TEST(ArrayEdgeCasesTest, SelfInsertionDuringReallocation) {

    std::cout << "INFO: Проверка самовставки a.insert(0, a[1]) в момент расширения буфера\n";

    Array<std::string> a(2);
    a.insert("A");
    a.insert("B");

    a.insert(0, a[1]);

    ASSERT_EQ(a.size(), 3) << "Размер должен стать 3 после расширения";
    EXPECT_EQ(a[0], "B")
        << "Элемент по индексу 0 должен совпадать с исходным a[1]";
    EXPECT_EQ(a[1], "A");
    EXPECT_EQ(a[2], "B");
}

TEST(ArrayEdgeCasesTest, SelfAssignment) {
    std::cout << "INFO: Проверка самоприсваивания a = a\n";

    Array<std::string> a;
    a.insert("one");
    a.insert("two");

    a = a;

    ASSERT_EQ(a.size(), 2) << "Самоприсваивание должно сохранить размер";
    EXPECT_EQ(a[0], "one") << "Самоприсваивание повредило элемент 0";
    EXPECT_EQ(a[1], "two") << "Самоприсваивание повредило элемент 1";
}

TEST(ArrayEdgeCasesTest, DestructorsAndNoLeaks) {
    std::cout << "INFO: Проверка на утечки памяти с помощью TrackedObject\n";

    TrackedObject::alive_count = 0;
    // делаем отдельно скоуп - проверка деструктора array
    {
        Array<TrackedObject> a(2);
        a.insert(TrackedObject(1));
        a.insert(TrackedObject(2));
        a.insert(TrackedObject(3));
        a.insert(0, TrackedObject(0));
        EXPECT_EQ(TrackedObject::alive_count, 4) << "Ожидалось 4 живых объекта после вставок";

        a.remove(1);
        EXPECT_EQ(TrackedObject::alive_count, 3) << "Ожидалось 3 живых объекта после удаления";

        Array<TrackedObject> b = a;
        EXPECT_EQ(TrackedObject::alive_count, 6) << "Ожидалось 6 живых объектов после копирования";
    }
    
    EXPECT_EQ(TrackedObject::alive_count, 0)
        << "Обнаружена утечка: вызваны не все деструкторы D:";
}

TEST(ArrayEdgeCasesTest, NonMovableTypeFallbackToCopy) {
    std::cout << "INFO: Проверка неперемещаемого типа (else в MoveConstruct)\n";

    Array<NoMoveObject> a(1);
    a.insert(NoMoveObject(10));
    a.insert(NoMoveObject(20));  
    a.insert(0, NoMoveObject(5));
    a.remove(1);

    ASSERT_EQ(a.size(), 2);
    EXPECT_EQ(a[0].value, 5) << "Неверное значение по индексу 0 для NoMoveObject";
    EXPECT_EQ(a[1].value, 20) << "Неверное значение по индексу 1 для NoMoveObject";
}

TEST(ArrayEdgeCasesTest, NestedArrays) {
    std::cout << "INFO: Проверка вложенного массива Array<Array<int>>\n";

    Array<Array<int>> matrix(1);
    for (int i = 0; i < 4; ++i) {
        Array<int> row;
        row.insert(i);
        row.insert(i * 10);
        matrix.insert(row);
    }

    ASSERT_EQ(matrix.size(), 4) << "Матрица должна содержать 4 строки";
    EXPECT_EQ(matrix[3][0], 3) << "Неверное значение matrix[3][0]";
    EXPECT_EQ(matrix[3][1], 30) << "Неверное значение matrix[3][1]";
}

TEST(ArrayEdgeCasesTest, OutOfMemoryThrowsBadAlloc) {
    std::cout << "INFO: Проверка выброса std::bad_alloc при возврате nullptr из std::malloc\n";

    EXPECT_THROW(
        {
          Array<HugeObject> huge(1000000);
          (void)huge;
        },
        std::bad_alloc)
        << "Конструктор должен выбросить std::bad_alloc, если std::malloc вернул nullptr";
}