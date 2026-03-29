#include <iostream>
#include <thread>
#include <functional>
#include <atomic>

#include <mutex>
#include <condition_variable>
#include <semaphore>

const int total_reindeers = 9, total_elves = 10;

std::binary_semaphore santa_sem{1};
std::counting_semaphore<total_reindeers> reindeer_sem{0};
std::counting_semaphore<total_elves> elves_sem{0};

std::counting_semaphore<3> elves_waiting_sem{3};

std::atomic<int> reindeer_count{0};
std::atomic<int> elves_need_help_count{0};

std::binary_semaphore print_sem{1};


void santa_routine(std::function<void()> prepareSleigh, std::function<void()> helpElves) {
    while (true) {
        santa_sem.acquire();
        if (reindeer_count.load() == total_reindeers) {
            prepareSleigh();
            for (int i = 0; i < total_reindeers; i++) {
                reindeer_sem.release();
                reindeer_count--;
            }
        } else if (elves_need_help_count.load() == 3) {
            helpElves();
            for (int i = 0; i < 3; i++) {
                elves_sem.release();
            }
        }
    }
}

void elves_routine(int id, std::function<void(int)> getHelp) {
    while (true) {
        elves_waiting_sem.acquire();
        print_sem.acquire();
        std::cout << "Elf " << id << " needs help." << std::endl;
        print_sem.release();
        elves_need_help_count++;
        if (elves_need_help_count.load() == 3) {
            santa_sem.release();
        }
        elves_sem.acquire();
    
        getHelp(id);
        elves_need_help_count--;
        elves_waiting_sem.release();
    }
}

void reindeers_routine(int id, std::function<void(int)> getHitched) {
    while (true) {
        reindeer_count++;
        print_sem.acquire();
        std::cout << "Reindeer " << id << " arrived." << std::endl;
        print_sem.release();
        if (reindeer_count.load() == total_reindeers) {
            santa_sem.release();
        }
        reindeer_sem.acquire();
    
        getHitched(id);    
    }
}

int main() {

    auto getHelp = [](int id) -> void {
        print_sem.acquire();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        std::cout << "Getting help from Santa for elf " << id << std::endl;
        print_sem.release();
    };

    auto getHitched = [](int id) -> void {
        print_sem.acquire();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        std::cout << "Reindeer " << id << " getting hitched to the sleigh." << std::endl;
        print_sem.release();
    };

    auto prepareSleigh = []() -> void {
        print_sem.acquire();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        std::cout << "Santa preparing the sleigh." << std::endl;
        print_sem.release();
    };

    auto helpElves = []() -> void {
        print_sem.acquire();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        std::cout << "Santa helping elves." << std::endl;
        print_sem.release();
    };

    std::thread t_santa(santa_routine, prepareSleigh, helpElves);
    std::thread t_elves[total_elves];
    std::thread t_reindeers[total_reindeers];

    for (int i = 0; i < total_elves; i++) {
        t_elves[i] = std::thread(elves_routine, i, getHelp);
    }
    for (int i = 0; i < total_reindeers; i++) {
        t_reindeers[i] = std::thread(reindeers_routine, i, getHitched);
    }

    t_santa.join();
    for (int i = 0; i < total_elves; i++) {
        t_elves[i].join();
    }

    for (int i = 0; i < total_reindeers; i++) {
        t_reindeers[i].join();
    }
    
    return 0;
}