#include "LoomApplication.h"
#include "LoomConnectionPool.h"
#include "LoomController.h"
#include "LoomChannel.h"
#include "user.pb.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{
constexpr int kThreadCount = 20;
constexpr int kRequestsPerThread = 500;

} // namespace

int main(int argc, char **argv)
{
    if (!LoomApplication::Init(argc, argv))
    {
        return 2;
    }

    LoomChannel channel;
    Kuser::UserServiceRpc_Stub stub(&channel);
    std::atomic<bool> start{false};
    std::atomic<int> success_count{0};
    std::atomic<int> failure_count{0};
    std::mutex error_mutex;
    std::string first_error;
    std::vector<std::thread> workers;
    workers.reserve(kThreadCount);

    for (int thread_index = 0; thread_index < kThreadCount; ++thread_index)
    {
        workers.emplace_back([&, thread_index]() {
            while (!start.load(std::memory_order_acquire))
            {
                std::this_thread::yield();
            }

            for (int request_index = 0;
                 request_index < kRequestsPerThread;
                 ++request_index)
            {
                LoomController controller;
                Kuser::LoginRequest request;
                Kuser::LoginResponse response;
                request.set_name(
                    "stage12-" + std::to_string(thread_index) + "-" +
                    std::to_string(request_index));
                request.set_pwd("stage12-password");

                stub.Login(&controller, &request, &response, nullptr);
                if (!controller.Failed() && response.success() &&
                    response.result().errcode() == 0)
                {
                    success_count.fetch_add(1, std::memory_order_relaxed);
                }
                else
                {
                    failure_count.fetch_add(1, std::memory_order_relaxed);
                    std::lock_guard<std::mutex> lock(error_mutex);
                    if (first_error.empty())
                    {
                        first_error = controller.ErrorText();
                    }
                }
            }
        });
    }

    const auto start_time = std::chrono::steady_clock::now();
    start.store(true, std::memory_order_release);
    for (std::thread &worker : workers)
    {
        worker.join();
    }
    const auto end_time = std::chrono::steady_clock::now();

    const double elapsed_seconds =
        std::chrono::duration<double>(end_time - start_time).count();
    const int total_requests = kThreadCount * kRequestsPerThread;
    const int successful = success_count.load(std::memory_order_relaxed);
    const int failed = failure_count.load(std::memory_order_relaxed);
    const double qps = elapsed_seconds > 0.0
                           ? static_cast<double>(successful) / elapsed_seconds
                           : 0.0;

    std::cout << "stage 12 concurrency results: "
              << "success=" << successful
              << " failure=" << failed
              << " total=" << total_requests
              << " elapsed_seconds=" << elapsed_seconds
              << " qps=" << qps
              << " active_connections="
              << LoomConnectionPool::GetInstance().TotalActiveConnections()
              << std::endl;

    if (failed != 0 && !first_error.empty())
    {
        std::cerr << "first error: " << first_error << std::endl;
    }

    return successful == total_requests && failed == 0 ? 0 : 1;
}
