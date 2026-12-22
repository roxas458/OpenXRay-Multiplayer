#pragma once
#include <memory>
#include <mutex>

namespace oxrmp {
// An immutable value handed from update to render. Only the pointer exchange
// is locked; readers keep their previous snapshot until they finish with it.
template<class T>
class SnapshotSlot {
public:
    std::shared_ptr<const T> load() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return value_;
    }
    void store(std::shared_ptr<const T> next) {
        std::lock_guard<std::mutex> lock(mutex_);
        value_.swap(next); // release the old snapshot after the lock is dropped
    }
private:
    mutable std::mutex mutex_;
    std::shared_ptr<const T> value_;
};
}
