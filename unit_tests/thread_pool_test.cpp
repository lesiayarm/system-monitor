#include <gtest/gtest.h>

#include <thread_pool/thread_pool.h>

#include <atomic>
#include <chrono>
#include <future>
#include <stdexcept>
#include <thread>

using namespace std::chrono_literals;

TEST(ThreadPoolTest, ExecutesTaskAndReturnsItsResult) {
    ThreadPool<int> pool(1);

    auto result = pool.addTask([] { return 42; });

    ASSERT_EQ(result.wait_for(1s), std::future_status::ready);
    EXPECT_EQ(result.get(), 42);
}

TEST(ThreadPoolTest, ExecutesSeveralTasksAndReturnsEachResult) {
    ThreadPool<int> pool(2);

    auto first = pool.addTask([] { return 10; });
    auto second = pool.addTask([] { return 20; });
    auto third = pool.addTask([] { return 30; });

    ASSERT_EQ(first.wait_for(1s), std::future_status::ready);
    ASSERT_EQ(second.wait_for(1s), std::future_status::ready);
    ASSERT_EQ(third.wait_for(1s), std::future_status::ready);
    EXPECT_EQ(first.get(), 10);
    EXPECT_EQ(second.get(), 20);
    EXPECT_EQ(third.get(), 30);
}

TEST(ThreadPoolTest, RunsTasksConcurrently) {
    ThreadPool<int> pool(2);
    std::promise<void> release_tasks;
    auto gate = release_tasks.get_future().share();
    std::atomic<int> started{0};

    auto first = pool.addTask([gate, &started] {
        ++started;
        gate.wait();
        return 1;
    });
    auto second = pool.addTask([gate, &started] {
        ++started;
        gate.wait();
        return 2;
    });

    // Both workers must start their task before either task is released.
    // This would time out with a single worker.
    const auto deadline = std::chrono::steady_clock::now() + 1s;
    while (started.load() != 2 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(1ms);
    }
    const auto both_started = started.load() == 2;
    release_tasks.set_value();

    ASSERT_TRUE(both_started);
    ASSERT_EQ(first.wait_for(1s), std::future_status::ready);
    ASSERT_EQ(second.wait_for(1s), std::future_status::ready);
    EXPECT_EQ(first.get(), 1);
    EXPECT_EQ(second.get(), 2);
}

TEST(ThreadPoolTest, FinishesQueuedTasksAfterStop) {
    ThreadPool<int> pool(1);
    std::promise<void> release;
    auto gate = release.get_future().share();

    // The only worker cannot reach the second task until stop() returns.
    auto first = pool.addTask([gate] {
        return gate.wait_for(2s) == std::future_status::ready;
    });
    auto second = pool.addTask([] { return 42; });

    pool.stop();
    release.set_value();

    ASSERT_EQ(first.wait_for(1s), std::future_status::ready);
    EXPECT_TRUE(first.get());
    ASSERT_EQ(second.wait_for(1s), std::future_status::ready);
    EXPECT_EQ(second.get(), 42);
}

TEST(ThreadPoolTest, PropagatesTaskExceptionThroughFuture) {
    ThreadPool<int> pool(1);
    auto result = pool.addTask([]() -> int {
        throw std::invalid_argument("Invalid task input");
    });

    ASSERT_EQ(result.wait_for(1s), std::future_status::ready);
    EXPECT_THROW(static_cast<void>(result.get()), std::invalid_argument);
}

TEST(ThreadPoolTest, OnlyFirstStopRequestsShutdown) {
    ThreadPool<int> pool(1);

    EXPECT_TRUE(pool.stop());
    EXPECT_FALSE(pool.stop());
}

TEST(ThreadPoolTest, RejectsTasksAfterStop) {
    ThreadPool<int> pool(1);
    pool.stop();

    EXPECT_THROW(pool.addTask([] { return 42; }), std::runtime_error);
}

TEST(ThreadPoolTest, RejectsZeroWorkers) {
    EXPECT_THROW({ ThreadPool<int> pool(0); }, std::invalid_argument);
}
