#pragma once

#include <sfcpp/internal.hpp>
#include <sfcpp/arch/iint.hpp>
#include <sfcpp/mm/pointers.hpp>

namespace mem {
    template <sfcpp::arch::u64 size, typename T>
    class static_bounded_buffer {
        private:
        T data[size]{};

        public:
        inline static_bounded_buffer() {
            
        };
        inline static_bounded_buffer(T data[size]) {
            for (sfcpp::arch::u64 i = 0; i < size; i++) {
                this->data[i] = data[i];
            }
        };

        static_bounded_buffer(static_bounded_buffer&& other) = default;

        inline static_bounded_buffer<size, T>& operator= (const static_bounded_buffer<size, T>& other) {
            if (this == &other)
                return *this;

            for (sfcpp::arch::u64 i = 0; i < size; i++) {
                this->data[i] = other[i];
            }

            return *this;
        }

        template <sfcpp::arch::u64 i>
        inline constexpr T& at() {
            static_assert(i < size);
            return this->data[i];
        } 

        inline const T& operator[](sfcpp::arch::u64 i) const {
            if (i >= size)
                _s::critical_err("Memory Error", "Attempted to dereference item %zu of static_bounded_buffer<%zu> (address %p)", i, size, &this->data + i);
            return this->data[i];
        };

        inline T& operator[](sfcpp::arch::u64 i) {
            if (i >= size)
                _s::critical_err("Memory Error", "Attempted to dereference item %zu of static_bounded_buffer<%zu> (address %p)", i, size, &this->data + i);
            return this->data[i];
        };

        inline T* get_data() {
            return this->data;
        };

        inline constexpr sfcpp::arch::u64 get_size() {
            return size;
        }

        inline static_bounded_buffer<size, T> copy() {
            return static_bounded_buffer<size, T>(data);
        };

        ~static_bounded_buffer() = default;
    };

    template <typename T>
    class bounded_buffer {
        private:
        mem::sptr<T> data;
        sfcpp::arch::u64 size;

        public:
        static inline bounded_buffer<T> uninitialised() {
            return bounded_buffer<T>(0, mem::sptr<T>());
        }
        inline bounded_buffer(sfcpp::arch::u64 size) {
            this->size = size;
            this->data = mem::sptr<T>(new T[size]{}, [](void* ptr){ delete[] (T*)ptr; });  // TODO: Replace with arena
        };
        inline bounded_buffer(sfcpp::arch::u64 size, mem::sptr<T> data) {
            this->size = size;
            this->data = data;
        };

        inline const T& operator[](sfcpp::arch::u64 i) const {
            if (i >= this->size)
                _s::critical_err("Memory Error", "Attempted to dereference item %zu of static_bounded_buffer<%zu> (address %p)", i, this->size, this->data.get_data() + i);
            return this->data[i];
        };

        inline T& operator[](sfcpp::arch::u64 i) {
            if (i >= this->size)
                _s::critical_err("Memory Error", "Attempted to dereference item %zu of static_bounded_buffer<%zu> (address %p)", i, this->size, (T*)this->data.get_data() + i);
            return this->data[i];
        };

        inline bounded_buffer<T>& operator=(const bounded_buffer<T>& other) {
            this->data = other.data;
            this->size = other.size;

            return *this;
        }

        inline bounded_buffer<T>& operator=(bounded_buffer<T>&& other) {
            if (this == &other)
                return *this;

            this->data = std::move(other.data);
            this->size = other.size;
            other.size = 0;

            return *this;
        }

        inline mem::sptr<T> get_data() {
            return this->data;
        };

        inline sfcpp::arch::u64 get_size() const {
            return this->size;
        }
    };
};
