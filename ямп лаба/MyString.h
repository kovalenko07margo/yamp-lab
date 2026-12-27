#pragma once

class MyString {
private:
    char* data;
    size_t len;

public:
    MyString() {
        data = new char[1];
        data[0] = '\0';
        len = 0;
    }

    MyString(const char* str) {
        if (!str) {
            data = new char[1];
            data[0] = '\0';
            len = 0;
            return;
        }
        len = 0;
        while (str[len] != '\0') len++;
        data = new char[len + 1];
        for (size_t i = 0; i <= len; i++) data[i] = str[i];
    }

    MyString(const MyString& other) {
        len = other.len;
        data = new char[len + 1];
        for (size_t i = 0; i <= len; i++) data[i] = other.data[i];
    }

    ~MyString() {
        delete[] data;
    }

    MyString& operator=(const MyString& other) {
        if (this != &other) {
            delete[] data;
            len = other.len;
            data = new char[len + 1];
            for (size_t i = 0; i <= len; i++) data[i] = other.data[i];
        }
        return *this;
    }

    void append(char c) {
        char* newData = new char[len + 2];
        for (size_t i = 0; i < len; i++) newData[i] = data[i];
        newData[len] = c;
        newData[len + 1] = '\0';
        delete[] data;
        data = newData;
        len++;
    }

    const char* c_str() const { return data; } 
    size_t length() const { return len; }

    bool operator==(const MyString& other) const { 
        if (len != other.len) return false;
        for (size_t i = 0; i < len; i++) {
            if (data[i] != other.data[i]) return false;
        }
        return true;
    }

    bool operator==(const char* str) const { 
        size_t i = 0;
        while (str[i] != '\0' && i < len) {
            if (data[i] != str[i]) return false;
            i++;
        }
        return (i == len && str[i] == '\0');
    }
};
