#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <semaphore>

class Semaphore {
private:
    std::mutex mtx;
    std::condition_variable cv;
    int count;

public:
    Semaphore(int initial = 0) : count(initial) {}
    
    void wait() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this]() { return count > 0; });
        count--;
    }
    
    void signal() {
        std::unique_lock<std::mutex> lock(mtx);
        count++;
        cv.notify_one();
    }
    
    void signal(int n) {
        std::unique_lock<std::mutex> lock(mtx);
        count += n;
        for (int i = 0; i < n; i++) {
            cv.notify_one();
        }
    }
};

class Barrier {
private:
    std::mutex mtx;
    std::condition_variable cv;
    int count;
    int total;

public:
    Barrier(int n) : count(0), total(n) {}
    
    void wait() {
        std::unique_lock<std::mutex> lock(mtx);
        count++;
        if (count == total) {
            count = 0;
            cv.notify_all();
        } else {
            cv.wait(lock);
        }
    }
};

class H2O {
private:
    Semaphore mutex;
    Semaphore hydroQueue;
    Semaphore oxyQueue;
    Barrier barrier;
    
    int hydrogen;
    int oxygen;
    
public:
    H2O() : mutex(1), hydroQueue(0), oxyQueue(0), barrier(3), hydrogen(0), oxygen(0) {}
    
    void oxygen_routine() {
        mutex.wait();
        oxygen += 1;
        
        if (hydrogen >= 2) {
            hydroQueue.signal(2);
            hydrogen -= 2;
            oxyQueue.signal();
            oxygen -= 1;
        } else {
            mutex.signal();
        }
        
        oxyQueue.wait();
        bond('O');
        
        barrier.wait();
        mutex.signal();
    }
    
    void hydrogen_routine() {
        mutex.wait();
        hydrogen += 1;
        
        if (hydrogen >= 2 && oxygen >= 1) {
            hydroQueue.signal(2);
            hydrogen -= 2;
            oxyQueue.signal();
            oxygen -= 1;
        } else {
            mutex.signal();
        }
        
        hydroQueue.wait();
        bond('H');
        
        barrier.wait();
    }
    
private:
    void bond(char c) {
        static std::mutex outputMutex;
        // std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Simulate bonding time
        
        std::lock_guard<std::mutex> lock(outputMutex);
        // std::cout << "H2O molecule formed by thread " << std::this_thread::get_id() << std::endl;
        std::cout << c;
    }
};

void oxygenThread(H2O& h2o, int id) {
    // std::this_thread::sleep_for(std::chrono::milliseconds(id * 10));
    h2o.oxygen_routine();
}

void hydrogenThread(H2O& h2o, int id) {
    // std::this_thread::sleep_for(std::chrono::milliseconds(id * 10));
    h2o.hydrogen_routine();
}

int o_cnt = 0, h_cnt = 0;

std::mutex mtx;
std::mutex outputMtx;
std::counting_semaphore<100> o_queue{0};
std::counting_semaphore<100> h_queue{0};
Barrier barrier(3);

void oxy_routine(std::function<void(char)> bond) {
    // std::unique_lock<std::mutex> lock(mtx);
    mtx.lock();
    o_cnt++;

    if (h_cnt >= 2) {
        h_queue.release(2);
        h_cnt -= 2;
        o_queue.release();
        o_cnt--;
    } else {
        // lock.unlock();
        mtx.unlock();
    }

    o_queue.acquire();
    bond('O');

    barrier.wait();
    mtx.unlock();
}

void hyd_routine(std::function<void(char)> bond) {
    mtx.lock();
    h_cnt++;

    if (h_cnt == 2 && o_cnt >= 1) {
        h_queue.release(2);
        h_cnt -= 2;
        o_queue.release();
        o_cnt--;
    } else {
        mtx.unlock();
    }

    h_queue.acquire();
    bond('H');

    barrier.wait();
}

int main() {
    
    auto bond = [](char c) -> void {
        std::lock_guard<std::mutex> lock(outputMtx);    
        std::cout << c;
    };

    std::vector<std::thread> threads;
    
    // Create oxygen and hydrogen threads in 1:2 ratio
    int oxygenCount = 4;
    int hydrogenCount = 8;
    
    std::cout << "Starting H2O formation with " << oxygenCount << " oxygen and " 
              << hydrogenCount << " hydrogen atoms" << std::endl;
    
    // Create oxygen threads
    // for (int i = 0; i < oxygenCount; i++) {
    //     threads.emplace_back(oxygenThread, std::ref(h2o), i);
    // }
    
    // // Create hydrogen threads  
    // for (int i = 0; i < hydrogenCount; i++) {
    //     threads.emplace_back(hydrogenThread, std::ref(h2o), i);
    // }
    const int molecules = 3;
    for (int i = 0; i < molecules; i++) {
        // threads.emplace_back(oxygenThread, std::ref(h2o), 3 * i + 0);
        // threads.emplace_back(hydrogenThread, std::ref(h2o), 3 * i + 1);
        // threads.emplace_back(hydrogenThread, std::ref(h2o), 3 * i + 2);
        threads.push_back(std::thread(oxy_routine, bond));
        threads.push_back(std::thread(hyd_routine, bond));
        threads.push_back(std::thread(hyd_routine, bond));
    }
    
    // Wait for all threads to complete
    for (auto& t : threads) {
        t.join();
    }
    
    std::cout << "\nAll H2O molecules formed successfully!" << std::endl;
    return 0;
}