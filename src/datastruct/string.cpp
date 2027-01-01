#include <sfcpp/datastruct/string.hpp>
#include <cstdlib>
#include <cstring>

using namespace sf;
using namespace sfcpp::arch;

// FIXME: Implement SSO (Small-String Optimization)

String::String(const char* data) {
    m_control_block = new StringControlBlock;
    m_control_block->m_storage = new StringStorage;
    m_control_block->m_storage->m_length = strlen(data);

    // To prevent calloc(0, 1)
    if (m_control_block->m_storage->m_length > 0)
        m_control_block->m_storage->m_data = (uchar*) calloc(m_control_block->m_storage->m_length, 1);
    else
        m_control_block->m_storage->m_data = (uchar*) calloc(1, 1);
    
    m_control_block->m_storage->references.store(1, std::memory_order_relaxed);
    m_control_block->references.store(1, std::memory_order_relaxed);
    memcpy(m_control_block->m_storage->m_data, data, m_control_block->m_storage->m_length);
}

String::String(const uchar* data) : String((const char*)data) {

};

String::String(mem::sptr<uchar> data) {
    m_control_block = new StringControlBlock;
    m_control_block->m_storage = new StringStorage;
    m_control_block->m_storage->m_length = strlen((char*)data.get_data());
    
    // To prevent calloc(0, 1)
    if (m_control_block->m_storage->m_length > 0)
        m_control_block->m_storage->m_data = (uchar*) calloc(m_control_block->m_storage->m_length, 1);
    else
        m_control_block->m_storage->m_data = (uchar*) calloc(1, 1);

    m_control_block->m_storage->references.store(1, std::memory_order_relaxed);
    m_control_block->references.store(1, std::memory_order_relaxed);
    memcpy(m_control_block->m_storage->m_data, data.get_data(), m_control_block->m_storage->m_length);
}

String::String(const String& other) {
    this->m_control_block = other.m_control_block;
    if (this->m_control_block)
        this->m_control_block->references.fetch_add(1, std::memory_order::relaxed);
}

String::String(String&& other) {
    this->m_control_block = other.m_control_block;
    other.m_control_block = NULL;
}

String& String::operator=(const String& other) {
    if (this == &other)
        return *this;

    this->release();
    this->m_control_block = other.m_control_block;
    if (this->m_control_block)
        this->m_control_block->references.fetch_add(1, std::memory_order::relaxed);
    return *this;
}

String& String::operator= (String&& other) {
    if (this == &other)
        return *this;

    this->release();
    this->m_control_block = other.m_control_block;
    other.m_control_block = NULL;
    return *this;
}

char* String::toCString() {
    char* c_string = (char*)calloc(m_control_block->m_storage->m_length + 1, 1);
    memcpy(c_string, m_control_block->m_storage->m_data, m_control_block->m_storage->m_length);
    return c_string;
}

mem::sptr<uchar> String::toCharStream() {
    mem::sptr<uchar> stream = mem::sptr<uchar>(
        calloc(m_control_block->m_storage->m_length + 1, 1),
        [](void* ptr) {
            free(ptr);
        }
    );
    memcpy(stream.get_data(), m_control_block->m_storage->m_data, m_control_block->m_storage->m_length);
    return stream;
}

String String::copy() {
    String s = String(*this);
    String::StringControlBlock* newControlBlock = new StringControlBlock;
    newControlBlock->m_storage = s.m_control_block->m_storage;
    s.m_control_block->references.fetch_sub(1);
    newControlBlock->references.store(1);
    s.m_control_block = newControlBlock;
    s.m_control_block->m_storage->references.fetch_add(1);

    return s;
}

void String::release() {
    if (!m_control_block)
        return;

    if (m_control_block->references.fetch_sub(1) == 1) {
        if (m_control_block->m_storage->references.fetch_sub(1) == 1) {
            free(m_control_block->m_storage->m_data);
            delete m_control_block->m_storage;
        }
        delete m_control_block;
    }

    m_control_block = NULL;
}

String::~String() {
    this->release();
}
