#pragma once
#ifndef ARRAY_H_
#define ARRAY_H_

#include <cstdlib>
#include <cassert>
#include <new>
#include <type_traits>
#include <utility>

template <typename T>
class Array final {
public:
    class Iterator {
        public:
            Iterator(T* start, T* end, int step);

            const T& get() const;
            void set(const T& value);
            void next();
            bool hasNext() const;

            T& operator*();
            const T& operator*() const;
            Iterator& operator++();
            Iterator operator++(int);

        private:
            T* ptr_;
            T* end_;
            int step_;
    };

    class ConstIterator {
        public:
            ConstIterator(const T* start, const T* end, int step);

            const T& get() const;
            void next();
            bool hasNext() const;

            const T& operator*() const;
            ConstIterator& operator++();
            ConstIterator operator++(int);

        private:
            const T* ptr_;
            const T* end_;
            int step_;
    };

    Array();
    explicit Array(int capacity);
    ~Array();

    Array(const Array& other);
    Array(Array&& other) noexcept;
    Array& operator=(Array other) noexcept;

    void Swap(Array& other) noexcept;

    int insert(const T& value);
    int insert(int index, const T& value);
    void remove(int index);

    const T& operator[](int index) const;
    T& operator[](int index);

    int size() const;

    Iterator iterator();
    ConstIterator iterator() const;
    Iterator reverseIterator();
    ConstIterator reverseIterator() const;

    T* begin();
    T* end();
    // перегрузки для константного массива
    const T* begin() const;
    const T* end() const;
    const T* cbegin() const;
    const T* cend() const;

private:
    static constexpr int kDefaultCapacity = 8;
    static constexpr int kGrowthFactor = 2;

    static void MoveConstruct(T* dest, T& src);
    void DestroyElements() noexcept;

    T* data_ = nullptr;
    int size_ = 0;
    int capacity_ = 0;
};

template <typename T>
Array<T>::Iterator::Iterator(T* start, T* end, int step) : ptr_(start), end_(end), step_(step) {}

template <typename T>
const T& Array<T>::Iterator::get() const {
    return *ptr_;
}

template <typename T>
void Array<T>::Iterator::set(const T& value) {
    *ptr_ = value;
}

template <typename T>
void Array<T>::Iterator::next() {
    ptr_ += step_;
}

template <typename T>
bool Array<T>::Iterator::hasNext() const {
    return ptr_ != end_;
}

template <typename T>
T& Array<T>::Iterator::operator*() {
    return *ptr_;
}

template <typename T>
const T& Array<T>::Iterator::operator*() const {
    return *ptr_;
}

template <typename T>
typename Array<T>::Iterator& Array<T>::Iterator::operator++() {
    next();
    return *this;
}

template <typename T>
typename Array<T>::Iterator Array<T>::Iterator::operator++(int) {
    Iterator tmp = *this;
    next();
    return tmp;
}

template <typename T>
Array<T>::ConstIterator::ConstIterator(const T* start, const T* end, int step) : ptr_(start), end_(end), step_(step) {}

template <typename T>
const T& Array<T>::ConstIterator::get() const {
    return *ptr_;
}

template <typename T>
void Array<T>::ConstIterator::next() {
    ptr_ += step_;
}

template <typename T>
bool Array<T>::ConstIterator::hasNext() const {
    return ptr_ != end_;
}

template <typename T>
const T& Array<T>::ConstIterator::operator*() const {
    return *ptr_;
}

template <typename T>
typename Array<T>::ConstIterator& Array<T>::ConstIterator::operator++() {
    next();
    return *this;
}

template <typename T>
typename Array<T>::ConstIterator Array<T>::ConstIterator::operator++(int) {
    ConstIterator tmp = *this;
    next();
    return tmp;
}

template <typename T>
Array<T>::Array() : Array(kDefaultCapacity) {}

template <typename T>
Array<T>::Array(int capacity) : size_(0), capacity_(capacity) {
    assert(capacity >= 0);
    if (capacity_ > 0) {
        data_ = static_cast<T*>(std::malloc(sizeof(T) * capacity_));
        if (data_ == nullptr) {
            capacity_ = 0;
            throw std::bad_alloc();
        }
    }
}

template <typename T>
Array<T>::~Array() {
    DestroyElements();
    std::free(data_);
}

template <typename T>
Array<T>::Array(const Array& other) : size_(0), capacity_(other.capacity_) {
    if (capacity_ > 0) {
        data_ = static_cast<T*>(std::malloc(sizeof(T) * capacity_));
        if (data_ == nullptr) {
            capacity_ = 0;
            throw std::bad_alloc();
        }
        for (int i = 0; i < other.size_; ++i) {
            new (data_ + i) T(other.data_[i]);
            ++size_;
        }
    }
}

template <typename T>
Array<T>::Array(Array&& other) noexcept : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
}

template <typename T>
Array<T>& Array<T>::operator=(Array other) noexcept {
    Swap(other);
    return *this;
}

template <typename T>
void Array<T>::Swap(Array& other) noexcept {
    T* tmp_data = data_;
    data_ = other.data_;
    other.data_ = tmp_data;

    int tmp_size = size_;
    size_ = other.size_;
    other.size_ = tmp_size;

    int tmp_capacity = capacity_;
    capacity_ = other.capacity_;
    other.capacity_ = tmp_capacity;
}

template <typename T>
int Array<T>::insert(const T& value) {
    return insert(size_, value);
}

template <typename T>
int Array<T>::insert(int index, const T& value) {

    assert(index >= 0 && index <= size_);

    if (size_ == capacity_) {

        int new_capacity = (capacity_ == 0) ? kDefaultCapacity : capacity_ * kGrowthFactor;
        T* new_data = static_cast<T*>(std::malloc(sizeof(T) * new_capacity));

        if (new_data == nullptr) {
            throw std::bad_alloc();
        }

        new (new_data + index) T(value);

        for (int i = 0; i < index; ++i) {
            MoveConstruct(new_data + i, data_[i]);
            data_[i].~T();
        }
        for (int i = index; i < size_; ++i) {
            MoveConstruct(new_data + i + 1, data_[i]);
            data_[i].~T();
        }

        std::free(data_);
        data_ = new_data;
        capacity_ = new_capacity;
    }
    else {
        T value_copy(value);
        for (int i = size_; i > index; --i) {
            MoveConstruct(data_ + i, data_[i - 1]);
            data_[i - 1].~T();
        }
        MoveConstruct(data_ + index, value_copy);
    }

    ++size_;
    return index;
}

template <typename T>
void Array<T>::remove(int index) {
    assert(index >= 0 && index < size_);
    data_[index].~T();
    for (int i = index; i < size_ - 1; ++i) {
        MoveConstruct(data_ + i, data_[i + 1]);
        data_[i + 1].~T();
    }
    --size_;
}

template <typename T>
const T& Array<T>::operator[](int index) const {
    assert(index >= 0 && index < size_);
    return data_[index];
}

template <typename T>
T& Array<T>::operator[](int index) {
    assert(index >= 0 && index < size_);
    return data_[index];
}

template <typename T>
int Array<T>::size() const {
    return size_;
}

template <typename T>
typename Array<T>::Iterator Array<T>::iterator() {
    return Iterator(data_, data_ + size_, 1);
}

template <typename T>
typename Array<T>::ConstIterator Array<T>::iterator() const {
    return ConstIterator(data_, data_ + size_, 1);
}

template <typename T>
typename Array<T>::Iterator Array<T>::reverseIterator() {
    return (size_ > 0) ? Iterator(data_ + size_ - 1, data_ - 1, -1) : Iterator(nullptr, nullptr, -1);
}

template <typename T>
typename Array<T>::ConstIterator Array<T>::reverseIterator() const {
    return (size_ > 0) ? ConstIterator(data_ + size_ - 1, data_ - 1, -1) : ConstIterator(nullptr, nullptr, -1);
}

template <typename T>
T* Array<T>::begin() {
    return data_;
}

template <typename T>
T* Array<T>::end() {
    return data_ + size_;
}

template <typename T>
const T* Array<T>::begin() const {
    return data_;
}

template <typename T>
const T* Array<T>::end() const {
    return data_ + size_;
}

template <typename T>
const T* Array<T>::cbegin() const {
    return data_;
}

template <typename T>
const T* Array<T>::cend() const {
    return data_ + size_;
}

template <typename T>
void Array<T>::MoveConstruct(T* dest, T& src) {
    // на уровне компиляции проверяем, можно ли перемещать объект типа T 
    if constexpr (std::is_move_constructible_v<T>) {
        new (dest) T(std::move(src));
    }
    else {
        new (dest) T(src);
    }
}

template <typename T>
void Array<T>::DestroyElements() noexcept {
    for (int i = 0; i < size_; ++i) {
        data_[i].~T();
    }
    size_ = 0;
}

#endif  // ARRAY_H_