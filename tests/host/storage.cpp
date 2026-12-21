// Synthetic bytes only. No real SD card, vault, or credential.
#include <Services/VaultStorage.h>
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <set>

namespace {
using Bytes = std::vector<uint8_t>;
using vault_storage::Result;
using vault_storage::save;

struct MemoryCard {
    std::map<std::string, Bytes> files;
    bool shortWrite = false, corrupt = false, shortRead = false, noOpen = false;
    bool noRead = false, failCleanup = false;
    size_t capacity = SIZE_MAX;
    unsigned renames = 0;
    std::set<unsigned> failRenames;
    struct File {
        MemoryCard& card;
        Bytes* bytes;
        size_t offset = 0;
        explicit operator bool() const { return bytes; }
        size_t size() const { return bytes->size(); }
        size_t write(const uint8_t* data, size_t n) {
            if (card.shortWrite) --n;
            n = std::min(n,card.capacity);
            bytes->assign(data, data + n);
            return n;
        }
        void flush() {
            if (card.corrupt) bytes->back() ^= 1;
        }
        void close() { bytes = nullptr; }
        size_t read(uint8_t* out, size_t count) {
            const size_t n = std::min(count, size() - offset) - (card.shortRead ? 1 : 0);
            std::copy_n(bytes->data() + offset, n, out);
            offset += n;
            return n;
        }
    };
    bool exists(const char* path) const { return files.count(path); }
    File open(const char* path, const char* mode) {
        if (cardUnavailable(mode)) return {*this, nullptr};
        if (*mode == 'w') files[path].clear();
        return {*this, exists(path) ? &files.at(path) : nullptr};
    }
    bool cardUnavailable(const char* mode) const { return noOpen || (*mode == 'r' && noRead); }
    bool rename(const char* from, const char* to) {
        if (failRenames.count(++renames) || !exists(from) || exists(to)) return false;
        files.emplace(to, files.at(from));
        files.erase(from);
        return true;
    }
    bool remove(const char* path) { return !failCleanup && files.erase(path) == 1; }
};
}

void checkStorage() {
    const std::string path = "/test.vault", prev = path + ".prev", next = path + ".next";
    const Bytes old(7, 0x13), fresh(769, 0x24);
    MemoryCard blank;
    assert(save(blank, path, {}, false) == Result::Failed);
    assert(save(blank, path, fresh, true) == Result::Failed && blank.files.empty());
    assert(save(blank, path, old, false) == Result::Saved);
    assert(save(blank, path, fresh, false) == Result::Failed && blank.files.at(path) == old);
    MemoryCard base;
    base.files[path] = old;
    for (int fault = 0; fault < 7; ++fault) {
        MemoryCard fs = base;
        switch (fault) {
            case 0: fs.noOpen = true; break;
            case 1: fs.shortWrite = true; break;
            case 2: fs.corrupt = true; break;
            case 3: fs.noRead = true; break;
            case 4: fs.shortRead = true; break;
            case 5: fs.failRenames = {1}; break;
            case 6: fs.failRenames = {2}; break;
        }
        assert(save(fs, path, fresh, true) == Result::Failed);
        assert(fs.files == base.files);
    }
    for (const auto& pending : {prev, next}) {
        MemoryCard fs = base;
        fs.files[pending] = {1, 2, 3};
        const auto before = fs.files;
        assert(save(fs, path, fresh, true) == Result::NeedsReview && fs.files == before);
    }
    for (size_t capacity=0; capacity<fresh.size(); ++capacity) {
        MemoryCard fs = base;
        fs.capacity = capacity;
        assert(save(fs,path,fresh,true)==Result::Failed && fs.files==base.files);
        fs.failCleanup = true;
        assert(save(fs,path,fresh,true)==Result::NeedsReview);
        assert(fs.files.at(path)==old && fs.files.at(next).size()==capacity);
        const auto snapshot = fs.files;
        fs.capacity = SIZE_MAX;
        fs.failCleanup = false;
        assert(save(fs,path,fresh,true)==Result::NeedsReview && fs.files==snapshot);
    }
    // Durable directory states at each rename boundary, independent of RAM.
    for (int step=0; step<=3; ++step) {
        MemoryCard reboot;
        if (step<=1) reboot.files[path]=old;
        else reboot.files[prev]=old;
        if (step==0) reboot.files[next]=Bytes(8,0x24);
        else if (step<3) reboot.files[next]=fresh;
        else reboot.files[path]=fresh;
        const auto snapshot = reboot.files;
        for (bool replace : {false,true}) {
            assert(save(reboot,path,fresh,replace)==Result::NeedsReview);
            assert(reboot.files==snapshot);
        }
    }
    std::cout << "PASS  769 full-card write cutoffs, failed cleanup and four simulated restart states\n";
    MemoryCard recovery = base;
    recovery.failRenames = {2, 3};
    assert(save(recovery, path, fresh, true) == Result::NeedsReview);
    assert(recovery.files.at(prev) == old && recovery.files.at(next) == fresh);
    const auto retained = recovery.files;
    assert(save(recovery, path, old, false) == Result::NeedsReview && recovery.files == retained);
    MemoryCard cleanup = base;
    cleanup.failCleanup = true;
    assert(save(cleanup, path, fresh, true) == Result::SavedWithPrevious);
    assert(cleanup.files.at(path) == fresh && cleanup.files.at(prev) == old);
    assert(save(base, path, fresh, true) == Result::Saved);
    assert(base.files.size() == 1 && base.files.at(path) == fresh);
    std::cout << "PASS  SD staging, multi-block verification, write/read faults, rollback and recovery files\n";
}
