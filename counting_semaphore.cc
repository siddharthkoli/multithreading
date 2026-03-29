#include <mutex>
#include <condition_variable>

// C++17-compatible counting semaphore implementation
class counting_semaphore {
    std::mutex mtx;
    std::condition_variable cv;
    int count;
public:
    explicit counting_semaphore(int initial) : count(initial) {}
    void acquire() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]{ return count > 0; });
        --count;
    }
    void release() {
        std::unique_lock<std::mutex> lock(mtx);
        ++count;
        cv.notify_one();
    }
    void release(int n) {
        std::unique_lock<std::mutex> lock(mtx);
        count += n;
        for (int i = 0; i < n; i++) {
          cv.notify_one();
        }
    }
};
