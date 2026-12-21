#pragma once
#include <string>
#include <map>
struct Preferences {
    std::map<std::string, std::string> values;
    void begin(const char*, bool) {}
    void end() {}
    inline static bool failWrites = false;
    size_t putString(const char* k, const char* s) {
        if (failWrites) return 0;
        values[k] = s;
        return values[k].size();
    }
    std::string getString(const char* k, const char* d) { return values.count(k) ? values.at(k) : d; }
    void putInt(const char*, int) {}
    int getInt(const char*, int d) { return d; }
    void remove(const char* k) { values.erase(k); }
    void clear() { values.clear(); }
};
