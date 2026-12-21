// ALONE-X-FAKE-LAG// language: C++, file: alone_x.cpp, target: Windows 11, MSVC
// *user-mode queue delay simulation; network timing shifts per game build and anticheat rules*
#include <chrono>
#include <cstdint>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <iostream>
#include <utility>

struct QueuedPacket {
    std::vector<uint8_t> payload;
    std::chrono::steady_clock::time_point release_at;
};

class AloneX {
public:
    explicit AloneX(uint32_t choke_ms) : choke_ms_(choke_ms), running_(true) {
        worker_ = std::thread([this]() { flush_loop(); });
    }

    ~AloneX() {
        running_ = false;
        if (worker_.joinable()) {
            worker_.join();
        }
    }

    void set_choke_ms(uint32_t ms) {
        std::lock_guard<std::mutex> lock(mtx_);
        choke_ms_ = ms;
    }

    void enqueue(std::vector<uint8_t> data) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto release_time = std::chrono::steady_clock::now() + std::chrono::milliseconds(choke_ms_);
        queue_.push(QueuedPacket{std::move(data), release_time});
    }

    bool pop_ready(std::vector<uint8_t>& out) {
        std::lock_guard<std::mutex> lock(ready_mtx_);
        if (ready_.empty()) {
            return false;
        }
        out = std::move(ready_.front());
        ready_.pop();
        return true;
    }

private:
    void flush_loop() {
        while (running_) {
            std::vector<std::vector<uint8_t>> due;
            {
                std::lock_guard<std::mutex> lock(mtx_);
                auto now = std::chrono::steady_clock::now();
                while (!queue_.empty() && queue_.front().release_at <= now) {
                    due.push_back(std::move(queue_.front().payload));
                    queue_.pop();
                }
            }
            if (!due.empty()) {
                std::lock_guard<std::mutex> rlock(ready_mtx_);
                for (auto& pkt : due) {
                    ready_.push(std::move(pkt));
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

    uint32_t choke_ms_;
    bool running_;
    std::mutex mtx_;
    std::mutex ready_mtx_;
    std::queue<QueuedPacket> queue_;
    std::queue<std::vector<uint8_t>> ready_;
    std::thread worker_;
};
int main() {
    AloneX simulator(100);

    std::cout << "ALONE X Started!\n";

    std::vector<uint8_t> packet = {1, 2, 3, 4};
    simulator.enqueue(packet);

    std::this_thread::sleep_for(
        std::chrono::milliseconds(150)
    );

    std::vector<uint8_t> output;

    if (simulator.pop_ready(output)) {
        std::cout << "Simulation Complete!\n";
    }

    std::cout << "Press Enter to exit...";
    std::cin.get();

    return 0;
}
