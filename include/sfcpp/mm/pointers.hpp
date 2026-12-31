#pragma once

#include <cstddef>
#include <cstdlib>
#include <sfcpp/arch/iint.hpp>
#include <sfcpp/internal.hpp>
#include <functional>
#include <new>
#include <atomic>
#include <exception>
#include <stdexcept>

// These are not reimplementations of STL smart pointers.
// Do not treat them as such.

namespace mem {
    namespace internal {
        struct control {
            void* original;
            std::function<void(void*)> freer;
            std::atomic<sfcpp::arch::u64> references = 1;
        };
        inline static void standard_ptr_freer(void* data) {
            free(data);
        }
    }

    template <typename T>
    class borrowed_ptr;

    template <typename T>
    class stolen_ptr;

    template <typename T>
    class ptr {
        private:
        void* data = NULL;
        std::function<void(void*)> freer = NULL;

        public:
        inline ptr(void* data) {
            this->data = data;
            this->freer = internal::standard_ptr_freer;
        };
        inline ptr(void* data, std::function<void(void*)> freer) {
            this->data = data;
            this->freer = freer;
        };
        inline ptr<T> operator+(const sfcpp::arch::u64& other) const {
            return ptr<T>((T*)this->data + other, this->freer);
        };
        inline ptr<T> operator+(ptr<T>& other) const {
            return ptr<T>((T*)this->data + (sfcpp::arch::u64)other.get_data(), this->freer);
        };
        inline ptr operator-(const sfcpp::arch::u64& other) const {
            return ptr((T*)this->data - other, this->freer);
        };
        inline std::ptrdiff_t operator-(ptr<T>& other) const {
            return (T*)this->data - (T*)other.get_data();
        };
        inline void free() {
            this->freer(this->data);
        };

        inline void* get_data() {
            return this->data;
        }
        inline T& operator*() {
            return *reinterpret_cast<T*>(this->data);
        }
        inline const T& operator*() const {
            return *reinterpret_cast<T*>(this->data);
        }
        inline T& operator[](sfcpp::arch::u64 i) {
            return *reinterpret_cast<T*>((T*)this->data+i);
        }
        inline const T& operator[](sfcpp::arch::u64 i) const {
            return *reinterpret_cast<T*>((T*)this->data+i);
        }
    };

    template <typename T>
    class sptr {
        private:
        void* data;
        internal::control* owner = nullptr;
        inline void release() noexcept {
            if (!owner)
                return;
            if (owner->references.fetch_sub(1) == 1) {
                internal::control* c = owner;
                c->freer(owner->original);
                c->~control();
                std::free(c);
            }
            owner = nullptr;
            data = nullptr;
        };
        inline void swap(sptr& other) noexcept {
            void* temp_data = data;
            internal::control* temp_owner = owner;

            data = other.data;
            owner = other.owner;

            other.data = temp_data;
            other.owner = temp_owner;
        }

        public:
        friend class borrowed_ptr<T>;
        friend class stolen_ptr<T>;

        inline sptr() noexcept : data(NULL), owner(NULL) {}
        inline sptr(void* data): sptr(data, std::free) {};
        inline sptr(void* data, std::function<void(void*)> freer) {
            if (data == NULL) {
                _s::critical_err("Memory Error", "Attempted to initialise safe pointer (mem::sptr) from a null pointer.");
            }
        
            try {
                owner = (internal::control*)malloc(sizeof(internal::control));
                if (owner == NULL) {
                    _s::critical_err("Allocation Error", "Failed to allocate %llu bytes", sizeof(internal::control));
                }
                new (owner) internal::control{data, freer, 1};
                this->data = data;
            } catch (...) {
                std::free(owner);
                freer(data);
                throw;
            }
        };
        inline sptr(const sptr& other) noexcept : data(other.data), owner(other.owner) {
            if (owner)
                owner->references.fetch_add(1, std::memory_order::acq_rel);
        };
        inline sptr(sptr&& other) noexcept : data(other.data), owner(other.owner) {
            other.data = NULL;
            other.owner = NULL;
        };
        inline ~sptr() {
            release();
        };

        inline sptr<T>& operator=(const sptr<T>& other) noexcept {
            if (this == &other)
                return *this;

            sptr<T> temp = other;
            this->swap(temp);

            return *this;
        };
        inline sptr& operator=(sptr&& other) noexcept {
            if (this == &other)
                return *this;

            this->swap(other);

            return *this;
        };

        inline sptr<T> operator+(const sfcpp::arch::u64& other) const {
            sptr<T> n = sptr<T>(*this);
            n.data = (T*)this->data + other;
            return n;
        };
        inline sptr<T> operator+(sptr& other) const {
            return *this + (sfcpp::arch::u64)other.get_data();
        };
        inline sptr<T> operator-(const sfcpp::arch::u64& other) const {
            sptr<T> n = sptr<T>(*this);
            n.data = (T*)this->data - other;
            return n;
        };
        inline std::ptrdiff_t operator-(sptr<T>& other) const {
            return (T*)this->data - (T*)other.get_data();
        };

        inline void* get_data() {
            return this->data;
        }

        inline T& operator*() {
            return *(T*)this->data;
        }
        inline T& operator[](sfcpp::arch::u64 i) {
            return *reinterpret_cast<T*>((T*)this->data+i);
        }
        inline const T& operator[](sfcpp::arch::u64 i) const {
            return *reinterpret_cast<T*>((T*)this->data+i);
        }

        inline borrowed_ptr<T> borrow() {
            return borrowed_ptr<T>(*this);
        }
    };

    template <typename T>
    class borrowed_ptr {
        private:
        void* data;
        internal::control* owner = nullptr;
        inline void release() noexcept {
            if (!owner)
                return;
            if (owner->references.fetch_sub(1, std::memory_order::acq_rel) == 1) {
                internal::control* c = owner;
                c->freer(owner->original);
                c->~control();
                std::free(c);
            }
            owner = nullptr;
            data = nullptr;
        };
        inline void swap(borrowed_ptr<T>& other) noexcept {
            void* temp_data = data;
            internal::control* temp_owner = owner;

            data = other.data;
            owner = other.owner;

            other.data = temp_data;
            other.owner = temp_owner;
        }

        public:
        friend class stolen_ptr<T>;
        inline borrowed_ptr() noexcept : data(NULL), owner(NULL) {}
        inline borrowed_ptr(void* data): borrowed_ptr<T>(data, std::free) {};
        inline borrowed_ptr(void* data, std::function<void(void*)> freer) {
            if (data == NULL) {
                _s::critical_err("Memory Error", "Attempted to initialise borrowed pointer (mem::borrowed_ptr) from a null pointer.");
            }
        
            try {
                owner = (internal::control*)malloc(sizeof(internal::control));
                if (owner == NULL) {
                    _s::critical_err("Allocation Error", "Failed to allocate %llu bytes", sizeof(internal::control));
                }
                new (owner) internal::control{data, freer, 1};
                this->data = data;
            } catch (...) {
                std::free(owner);
                freer(data);
                throw;
            }
        };
        inline borrowed_ptr(const borrowed_ptr<T>& other) noexcept : data(other.data), owner(other.owner) {
            if (owner)
                owner->references.fetch_add(1);
        };
        inline borrowed_ptr(borrowed_ptr<T>&& other) noexcept : data(other.data), owner(other.owner) {
            other.data = NULL;
            other.owner = NULL;
        };
        inline borrowed_ptr(const sptr<T>& other) noexcept : data(other.data), owner(other.owner) {
            if (owner)
                owner->references.fetch_add(1);
        }
        inline borrowed_ptr(sptr<T>&& other) noexcept : data(other.data), owner(other.owner) {
            other.data = NULL;
            other.owner = NULL;
        };
        inline ~borrowed_ptr() {
            release();
        };

        inline borrowed_ptr<T>& operator=(const borrowed_ptr<T>& other) noexcept {
            if (this == &other)
                return *this;

            borrowed_ptr<T> temp = other;
            this->swap(temp);
            return *this;
        };
        inline borrowed_ptr<T>& operator=(borrowed_ptr<T>&& other) noexcept {
            if (this == &other)
                return *this;

            this->swap(other);

            return *this;
        };

        inline borrowed_ptr<T> operator+(const sfcpp::arch::u64& other) const {
            borrowed_ptr<T> n = borrowed_ptr<T>(*this);
            n.data = (T*)this->data + other;
            return n;
        };
        inline borrowed_ptr<T> operator+(const borrowed_ptr& other) const {
            return *this + (sfcpp::arch::u64)other.data;
        };
        inline borrowed_ptr<T> operator-(const sfcpp::arch::u64& other) const {
            borrowed_ptr<T> n = borrowed_ptr<T>(*this);
            n.data = (T*)this->data - other;
            return n;
        };
        inline std::ptrdiff_t operator-(const borrowed_ptr<T>& other) const {
            return (T*)this->data - (T*)other.data;
        };

        inline T operator*() {
            return *(T*)this->data;
        }
        inline T operator[](sfcpp::arch::u64 i) {
            return *reinterpret_cast<T*>((T*)this->data+i);
        }
        inline const T operator[](sfcpp::arch::u64 i) const {
            return *reinterpret_cast<T*>((T*)this->data+i);
        }

        inline void set(T value) {
            *(T*)this->data = value;
        }

        inline void set(T value, sfcpp::arch::u64 index) {
            ((T*)this->data)[index] = value;
        }
    };

    template <typename T>
    class stolen_ptr {
        private:
        void* data;
        internal::control* owner = nullptr;
        inline void release() noexcept {
            if (!owner)
                return;
            if (owner->references.fetch_sub(1, std::memory_order::acq_rel) == 1) {
                internal::control* c = owner;
                c->freer(owner->original);
                c->~control();
                std::free(c);
            }
            owner = nullptr;
            data = nullptr;
        };
        inline void swap(stolen_ptr<T>& other) noexcept {
            void* temp_data = data;
            internal::control* temp_owner = owner;

            data = other.data;
            owner = other.owner;

            other.data = temp_data;
            other.owner = temp_owner;
        }

        public:
        inline stolen_ptr() noexcept : data(NULL), owner(NULL) {}
        inline stolen_ptr(void* data): stolen_ptr<T>(data, std::free) {};
        inline stolen_ptr(void* data, std::function<void(void*)> freer) {
            if (data == NULL) {
                _s::critical_err("Memory Error", "Attempted to initialise stolen pointer (mem::stolen_ptr) from a null pointer.");
            }
        
            try {
                owner = (internal::control*)malloc(sizeof(internal::control));
                if (owner == NULL) {
                    _s::critical_err("Allocation Error", "Failed to allocate %llu bytes", sizeof(internal::control));
                }
                new (owner) internal::control{data, freer, 1};
                this->data = data;
            } catch (...) {
                std::free(owner);
                freer(data);
                throw;
            }
        };
        inline stolen_ptr(stolen_ptr<T>& other) noexcept : data(other.data), owner(other.owner) {
            if (owner) {
                owner->references.fetch_add(1);
                other.release();
            }
        };
        inline stolen_ptr(stolen_ptr<T>&& other) noexcept : data(other.data), owner(other.owner) {
            other.data = NULL;
            other.owner = NULL;
        };
        inline stolen_ptr(sptr<T>& other) : data(other.data), owner(other.owner) {
            if (owner) {
                if (owner->references.fetch_add(1) > 1) {
                    owner->references.fetch_sub(1);
                    throw std::runtime_error("Attempted to construct a stolen pointer (mem::stolen_ptr) from data with multiple referencing smart pointers.");
                }
                other.release();
            }
        }
        inline stolen_ptr(sptr<T>&& other) : data(other.data), owner(other.owner) {
            if (owner && owner->references.load(std::memory_order::seq_cst) > 1) {
                throw std::runtime_error("Attempted to construct a stolen pointer (mem::stolen_ptr) from data with multiple referencing smart pointers.");
            }
            other.data = NULL;
            other.owner = NULL;
        };
        explicit inline stolen_ptr(borrowed_ptr<T>& other) : data(other.data), owner(other.owner) {
            if (owner) {
                if (owner->references.fetch_add(1) > 1) {
                    owner->references.fetch_sub(1);
                    throw std::runtime_error("Attempted to construct a stolen pointer (mem::stolen_ptr) from data with multiple referencing smart pointers.");
                }
                other.release();
            }
        }
        explicit inline stolen_ptr(borrowed_ptr<T>&& other) : data(other.data), owner(other.owner) {
            if (owner && owner->references.load(std::memory_order::seq_cst) > 1) {
                throw std::runtime_error("Attempted to construct a stolen pointer (mem::stolen_ptr) from data with multiple referencing smart pointers.");
            }
            other.data = NULL;
            other.owner = NULL;
        };
        inline ~stolen_ptr() {
            release();
        };

        inline stolen_ptr<T>& operator=(stolen_ptr<T>& other) noexcept {
            if (this == &other)
                return *this;

            stolen_ptr<T> temp = other;
            this->swap(temp);
            return *this;
        };
        inline stolen_ptr<T>& operator=(stolen_ptr<T>&& other) noexcept {
            if (this == &other)
                return *this;

            this->swap(other);

            return *this;
        };

        inline stolen_ptr<T> operator+(const sfcpp::arch::u64& other) {
            stolen_ptr<T> n = stolen_ptr<T>(*this);
            n.data = (T*)this->data + other;
            return n;
        };
        inline stolen_ptr<T> operator+(stolen_ptr& other) {
            return *this + (sfcpp::arch::u64)other.get_data();
        };
        inline stolen_ptr<T> operator-(const sfcpp::arch::u64& other) {
            stolen_ptr<T> n = stolen_ptr<T>(*this);
            n.data = (T*)this->data - other;
            return n;
        };
        inline std::ptrdiff_t operator-(stolen_ptr<T>& other) const {
            return (T*)this->data - (T*)other.get_data();
        };

        inline T& operator*() {
            return *(T*)this->data;
        }
        inline T& operator[](sfcpp::arch::u64 i) {
            return *reinterpret_cast<T*>((T*)this->data+i);
        }
        inline const T& operator[](sfcpp::arch::u64 i) const {
            return *reinterpret_cast<T*>((T*)this->data+i);
        }

        inline void* get_data() {
            return this->data;
        }
    };
}
