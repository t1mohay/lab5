#include <stdexcept>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

#include "SharedPtr.hpp"
#include "UniquePtr.hpp"

namespace {

struct Item {
    int value;
};

struct Tracked {
    int& destroyed;

    ~Tracked() { ++destroyed; }
};

struct CountingDeleter {
    int& calls;

    void operator()(int* ptr) const noexcept {
        ++calls;
        delete ptr;
    }
};

// Запрет копирования проверяется при компиляции.
static_assert(!std::is_copy_constructible_v<UniquePtr<int>>);
static_assert(!std::is_copy_assignable_v<UniquePtr<int>>);

// Проверяем, что конструктор по умолчанию создаёт пустой указатель.
TEST(UniquePtrTest, DefaultPointerIsEmpty) {
    UniquePtr<int> ptr;

    EXPECT_EQ(ptr.get(), nullptr);
    EXPECT_FALSE(ptr);
}

// Проверяем создание из сырого указателя и доступ к объекту через * и ->.
TEST(UniquePtrTest, TakesAndAccessesRawPointer) {
    auto* raw = new Item{42};
    UniquePtr<Item> ptr(raw);

    ASSERT_EQ(ptr.get(), raw);
    EXPECT_TRUE(ptr);
    EXPECT_EQ((*ptr).value, 42);
    EXPECT_EQ(ptr->value, 42);
}

// Проверяем, что объект удаляется при выходе владельца из блока.
TEST(UniquePtrTest, DestroysObjectOnScopeExit) {
    int destroyed = 0;
    {
        UniquePtr<Tracked> ptr(new Tracked{destroyed});
        EXPECT_EQ(destroyed, 0);
    }

    EXPECT_EQ(destroyed, 1);
}

// Проверяем, что новый владелец забирает адрес, а старый становится пустым.
TEST(UniquePtrTest, MoveConstructorTransfersOwnership) {
    auto* raw = new int(42);
    UniquePtr<int> source(raw);
    UniquePtr<int> target(std::move(source));

    EXPECT_EQ(source.get(), nullptr);
    EXPECT_EQ(target.get(), raw);
}

// Проверяем, что перемещающее присваивание удаляет прежний объект получателя.
TEST(UniquePtrTest, MoveAssignmentDestroysOldObject) {
    int destroyed = 0;
    UniquePtr<Tracked> target(new Tracked{destroyed});
    auto* raw = new Tracked{destroyed};
    UniquePtr<Tracked> source(raw);

    target = std::move(source);

    EXPECT_EQ(destroyed, 1);
    EXPECT_EQ(source.get(), nullptr);
    EXPECT_EQ(target.get(), raw);
}

// Проверяем, что release() отдаёт адрес, сохраняя объект живым.
TEST(UniquePtrTest, ReleaseReturnsPointerWithoutDeleting) {
    int destroyed = 0;
    auto* raw = new Tracked{destroyed};
    UniquePtr<Tracked> ptr(raw);

    Tracked* released = ptr.release();

    ASSERT_EQ(ptr.get(), nullptr);
    ASSERT_EQ(released, raw);
    ASSERT_EQ(destroyed, 0);
    delete released;
    EXPECT_EQ(destroyed, 1);
}

// Проверяем удаление старого объекта при замене и очистке указателя.
TEST(UniquePtrTest, ResetReplacesAndClearsPointer) {
    int destroyed = 0;
    UniquePtr<Tracked> ptr(new Tracked{destroyed});
    auto* replacement = new Tracked{destroyed};

    ptr.reset(replacement);
    EXPECT_EQ(ptr.get(), replacement);
    EXPECT_EQ(destroyed, 1);

    ptr.reset();
    EXPECT_EQ(ptr.get(), nullptr);
    EXPECT_EQ(destroyed, 2);
}

// Проверяем, что swap() меняет адреса двух объектов местами.
TEST(UniquePtrTest, SwapExchangesPointers) {
    UniquePtr<int> first(new int(10));
    UniquePtr<int> second(new int(20));
    int* first_raw = first.get();
    int* second_raw = second.get();

    first.swap(second);

    EXPECT_EQ(first.get(), second_raw);
    EXPECT_EQ(second.get(), first_raw);
}

// Проверяем вызов пользовательского удалителя при reset() и уничтожении владельца.
TEST(UniquePtrTest, CallsCustomDeleter) {
    int calls = 0;
    {
        UniquePtr<int, CountingDeleter> ptr(new int(10), CountingDeleter{calls});
        ptr.reset(new int(20));
        EXPECT_EQ(calls, 1);
    }

    EXPECT_EQ(calls, 2);
}

// Проверяем, что объект удаляется при выходе из блока из-за исключения.
TEST(UniquePtrTest, DestroysObjectOnException) {
    int destroyed = 0;

    EXPECT_THROW({
        UniquePtr<Tracked> ptr(new Tracked{destroyed});
        throw std::runtime_error("test");
    }, std::runtime_error);

    EXPECT_EQ(destroyed, 1);
}

// Проверяем, что у пустого указателя нет адреса и счётчик равен нулю.
TEST(SharedPtrTest, DefaultPointerIsEmpty) {
    SharedPtr<int> ptr;

    EXPECT_EQ(ptr.get(), nullptr);
    EXPECT_EQ(ptr.use_count(), 0u);
    EXPECT_FALSE(ptr);
}

// Проверяем создание из сырого указателя и доступ к объекту через * и ->.
TEST(SharedPtrTest, TakesAndAccessesRawPointer) {
    auto* raw = new Item{42};
    SharedPtr<Item> ptr(raw);

    ASSERT_EQ(ptr.get(), raw);
    EXPECT_EQ(ptr.use_count(), 1u);
    EXPECT_TRUE(ptr);
    EXPECT_EQ((*ptr).value, 42);
    EXPECT_EQ(ptr->value, 42);
}

// Проверяем, что счётчик растёт при копировании и уменьшается при уничтожении копии.
TEST(SharedPtrTest, CopyIncreasesCountUntilDestroyed) {
    SharedPtr<int> first(new int(42));
    {
        SharedPtr<int> second = first;
        EXPECT_EQ(second.get(), first.get());
        EXPECT_EQ(first.use_count(), 2u);
        EXPECT_EQ(second.use_count(), 2u);
    }

    EXPECT_EQ(first.use_count(), 1u);
}

// Проверяем, что при копирующем присваивании получатель удаляет свой прежний объект и делит новый.
TEST(SharedPtrTest, CopyAssignmentReleasesOldOwnership) {
    int destroyed = 0;
    SharedPtr<Tracked> target(new Tracked{destroyed});
    SharedPtr<Tracked> source(new Tracked{destroyed});

    target = source;

    EXPECT_EQ(destroyed, 1);
    EXPECT_EQ(target.get(), source.get());
    EXPECT_EQ(source.use_count(), 2u);
}

// Проверяем, что конструктор перемещения передаёт владение без изменения счётчика.
TEST(SharedPtrTest, MoveConstructorKeepsCount) {
    SharedPtr<int> first(new int(42));
    SharedPtr<int> source = first;
    SharedPtr<int> target(std::move(source));

    EXPECT_EQ(source.get(), nullptr);
    EXPECT_EQ(source.use_count(), 0u);
    EXPECT_EQ(target.get(), first.get());
    EXPECT_EQ(target.use_count(), 2u);
}

// Проверяем, что получатель освобождает прежний объект и забирает владение у источника.
TEST(SharedPtrTest, MoveAssignmentReleasesOldOwnership) {
    int destroyed = 0;
    SharedPtr<Tracked> target(new Tracked{destroyed});
    SharedPtr<Tracked> source(new Tracked{destroyed});
    Tracked* raw = source.get();

    target = std::move(source);

    EXPECT_EQ(destroyed, 1);
    EXPECT_EQ(source.get(), nullptr);
    EXPECT_EQ(source.use_count(), 0u);
    EXPECT_EQ(target.get(), raw);
    EXPECT_EQ(target.use_count(), 1u);
}

// Проверяем, что reset() убирает одного владельца и удаляет объект при уходе последнего.
TEST(SharedPtrTest, ResetReleasesOnlyOneOwner) {
    int destroyed = 0;
    SharedPtr<Tracked> first(new Tracked{destroyed});
    SharedPtr<Tracked> second = first;

    first.reset();
    EXPECT_EQ(first.get(), nullptr);
    EXPECT_EQ(first.use_count(), 0u);
    EXPECT_EQ(second.use_count(), 1u);
    EXPECT_EQ(destroyed, 0);

    second.reset();
    EXPECT_EQ(destroyed, 1);
}

// Проверяем, что объект живёт до выхода последнего владельца из блока.
TEST(SharedPtrTest, DestroysObjectWhenLastOwnerLeavesScope) {
    int destroyed = 0;
    {
        SharedPtr<Tracked> last;
        {
            SharedPtr<Tracked> first(new Tracked{destroyed});
            last = first;
        }
        EXPECT_EQ(destroyed, 0);
    }

    EXPECT_EQ(destroyed, 1);
}

// Проверяем, что при обмене каждый адрес переходит вместе со своим счётчиком.
TEST(SharedPtrTest, SwapExchangesPointersAndCounts) {
    SharedPtr<int> first(new int(10));
    SharedPtr<int> copy = first;
    SharedPtr<int> second(new int(20));
    int* second_raw = second.get();

    first.swap(second);

    EXPECT_EQ(first.get(), second_raw);
    EXPECT_EQ(first.use_count(), 1u);
    EXPECT_EQ(second.get(), copy.get());
    EXPECT_EQ(second.use_count(), 2u);
}

// Проверяем, что при присваивании самому себе сохраняются адрес и счётчик.
TEST(SharedPtrTest, SelfAssignmentKeepsObject) {
    int destroyed = 0;
    SharedPtr<Tracked> ptr(new Tracked{destroyed});
    Tracked* raw = ptr.get();
    const SharedPtr<Tracked>& same = ptr;

    ptr = same;

    EXPECT_EQ(ptr.get(), raw);
    EXPECT_EQ(ptr.use_count(), 1u);
    EXPECT_EQ(destroyed, 0);
}

// Проверяем, что при исключении деструктор последнего владельца удаляет объект.
TEST(SharedPtrTest, DestroysObjectOnException) {
    int destroyed = 0;

    EXPECT_THROW({
        SharedPtr<Tracked> ptr(new Tracked{destroyed});
        throw std::runtime_error("test");
    }, std::runtime_error);

    EXPECT_EQ(destroyed, 1);
}

} // namespace
