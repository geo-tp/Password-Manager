#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace vault_storage {
enum class Result { Saved, Failed, NeedsReview, SavedWithPrevious };

// Single writer. Keep both siblings in the same directory as the vault.
// FAT renames are not a power-loss guarantee. Never consume an old sibling
// automatically, since it may be the user's only recoverable copy.
template<class Filesystem>
Result save(Filesystem& fs, const std::string& path,
            const std::vector<uint8_t>& bytes, bool replace) {
    if (path.empty() || bytes.empty()) return Result::Failed;
    const auto next = path + ".next";
    const auto prev = path + ".prev";
    if (fs.exists(next.c_str()) || fs.exists(prev.c_str())) return Result::NeedsReview;
    if (fs.exists(path.c_str()) != replace) return Result::Failed;

    const auto cancel = [&] {
        return fs.remove(next.c_str()) ? Result::Failed : Result::NeedsReview;
    };
    auto output = fs.open(next.c_str(), "w");
    if (!output) return Result::Failed;
    const size_t written = output.write(bytes.data(), bytes.size());
    output.flush();
    output.close();
    if (written != bytes.size()) return cancel();

    // Verify after close, with bounded temporary RAM on the original K132.
    auto check = fs.open(next.c_str(), "r");
    bool matches = check && check.size() == bytes.size();
    uint8_t block[256];
    for (size_t offset = 0; matches && offset < bytes.size();) {
        const size_t left = bytes.size() - offset;
        const size_t count = left < sizeof(block) ? left : sizeof(block);
        matches = check.read(block, count) == count &&
                  std::memcmp(bytes.data() + offset, block, count) == 0;
        offset += count;
    }
    check.close();
    if (!matches) return cancel();

    if (replace && !fs.rename(path.c_str(), prev.c_str())) return cancel();
    if (!fs.rename(next.c_str(), path.c_str())) {
        if (replace && !fs.rename(prev.c_str(), path.c_str())) return Result::NeedsReview;
        return cancel();
    }
    if (replace && !fs.remove(prev.c_str())) return Result::SavedWithPrevious;
    return Result::Saved;
}
} // namespace vault_storage
