#include <sfcpp/arch/iint.hpp>
#include <sfcpp/mm/pointers.hpp>
#include <atomic>

namespace sf {
    // This thing shares memory by default, or when .copy() is called uses CoW,
    // hence the complex code. Sorry dear users (not really)!
    class String {
        private:
        // I'm so sorry.
        struct StringStorage {  // Per-Data
            sfcpp::arch::u64 m_length;
            sfcpp::arch::uchar* m_data;  // not null-terminated
            std::atomic<sfcpp::arch::u64> references;  // number of groups
        };
        struct StringControlBlock {  // Per-Group
            StringStorage* m_storage;
            std::atomic<sfcpp::arch::u64> references;  // instances in this group
        };
        mutable StringControlBlock *m_control_block;
        void release();
        
        public:
        String(const char* data);
        String(const sfcpp::arch::uchar* data);
        String(mem::sptr<sfcpp::arch::uchar> data);
        String(const String& other);
        String(String&& other);

        String& operator= (const String& other);
        String& operator= (String&& other);

        char* toCString();
        mem::sptr<sfcpp::arch::uchar> toCharStream();

        String copy();

        ~String();
    };
}
