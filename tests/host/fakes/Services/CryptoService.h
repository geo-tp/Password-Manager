#pragma once
#include <cstdlib>
#include <string>

// Host-only dependency for editing existing synthetic entries. Abort if the
// test accidentally enters the password generation path.
struct CryptoService {
    std::string generateRandomString(size_t) { std::abort(); }
};
