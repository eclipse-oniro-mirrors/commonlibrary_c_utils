/*
 * Copyright (c) 2021 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <gtest/gtest.h>
#include "thread_ex.h"
#include <iostream>
#include <cstdio>
#include <atomic>
#include <chrono>
#include <future>
#include <thread>
#include <vector>
#include <sys/prctl.h>
#include <sys/resource.h>
using namespace testing::ext;
using namespace std;

namespace OHOS {
namespace {
static int times = 0;
using ThreadRunFunc = bool (*)(int& data);

class UtilsThreadTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void UtilsThreadTest::SetUpTestCase(void)
{
    // input testsuit setup step
}

void UtilsThreadTest::TearDownTestCase(void)
{
    // input testsuit teardown step
}

void UtilsThreadTest::SetUp(void)
{
    // recover times
    times = 0;
}

void UtilsThreadTest::TearDown(void)
{
    // recover times
    times = 0;
}

bool TestRun01(int& data)
{
    ++data;
    return false;
}

bool TestRun02(int& data)
{
    ++data;
    return true;
}

bool TestRun03(int& data)
{
    static const int TRY_TIMES = 10;
    if (times <= TRY_TIMES) {
        ++data;
        return true;
    }

    return false;
}

constexpr int DEFAULT_PRIO = 0;
const std::string& DEFAULT_THREAD_NAME = "default";

class TestThread : public OHOS::Thread {
public:
    TestThread(const int data, const bool readyToWork, ThreadRunFunc runFunc)
        : data_(data), priority_(DEFAULT_PRIO), name_(DEFAULT_THREAD_NAME), readyToWork_(readyToWork), runFunc_(runFunc)
        {};

    TestThread() = delete;
    ~TestThread() {}

    bool ReadyToWork() override;

    int data_;
    int priority_;
    std::string name_;
protected:
    bool Run() override;

private:
    bool readyToWork_;
    ThreadRunFunc runFunc_;
};

bool TestThread::ReadyToWork()
{
    return readyToWork_;
}

bool TestThread::Run()
{
    priority_ = getpriority(PRIO_PROCESS, 0);
    char threadName[MAX_THREAD_NAME_LEN + 1] = {0};
    prctl(PR_GET_NAME, threadName, 0, 0);
    name_ = threadName;

    if (runFunc_ != nullptr) {
        return (*runFunc_)(data_);
    }

    return false;
}

/*
 * @tc.name: testThread001
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread001, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread> test = std::make_unique<TestThread>(0, false, TestRun01);
    ThreadStatus status = test->Start("test_thread_01", THREAD_PROI_LOW, 1024);
    EXPECT_EQ(status == ThreadStatus::OK, true);

    pthread_t thread = test->GetThread();

    // pthread_equal return non-zero if equal
    EXPECT_EQ(pthread_equal(thread, -1) != 0, (test->IsRunning() ? false : true));

    // ReadyToWork return false, RUN will not be called!
    EXPECT_EQ(test->priority_, DEFAULT_PRIO);
    EXPECT_EQ(test->name_, DEFAULT_THREAD_NAME);

    // get stacksize of thread, may be different because of system memory align
    EXPECT_EQ(test->data_, 0);
    test->NotifyExitSync();
    sleep(1);
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

/*
 * @tc.name: testThread002
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread002, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread> test = std::make_unique<TestThread>(0, true, TestRun01);
    ThreadStatus status = test->Start("test_thread_02", THREAD_PROI_LOW, 1024);

    EXPECT_EQ(status == ThreadStatus::OK, true);

    sleep(1); // let the new thread has chance to run

    // pthread_equal return non-zero if equal, RUN return false,may exit already
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));

    // ReadyToWork return true, RUN will be called!
    EXPECT_EQ(test->priority_, THREAD_PROI_LOW);
    EXPECT_EQ(test->name_, "test_thread_02");

    EXPECT_EQ(test->data_, 1);
    test->NotifyExitSync();
    sleep(1);
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

/*
 * @tc.name: testThread003
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread003, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread> test = std::make_unique<TestThread>(0, false, TestRun02);
    ThreadStatus status = test->Start("test_thread_03", THREAD_PROI_LOW, 1024);
    EXPECT_EQ(status == ThreadStatus::OK, true);

    pthread_t thread = test->GetThread();

    // pthread_equal return non-zero if equal
    EXPECT_EQ(pthread_equal(thread , -1) != 0, (test->IsRunning() ? false : true));

    // ReadyToWork return false, RUN will not be called!
    EXPECT_EQ(test->priority_, DEFAULT_PRIO);
    EXPECT_EQ(test->name_, DEFAULT_THREAD_NAME);

    EXPECT_EQ(test->data_, 0);
    test->NotifyExitSync();
    sleep(1);
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

/*
 * @tc.name: testThread004
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread004, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread> test = std::make_unique<TestThread>(0, true, TestRun02);
    ThreadStatus status = test->Start("test_thread_04", THREAD_PROI_LOW, 1024);

    EXPECT_EQ(status == ThreadStatus::OK, true);

    sleep(1); // let the new thread has chance to run

    // pthread_equal return non-zero if equal, RUN return false,may exit already
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));

    // ReadyToWork return true, RUN will be called!
    EXPECT_EQ(test->priority_, THREAD_PROI_LOW);
    EXPECT_EQ(test->name_, "test_thread_04");

    EXPECT_GT(test->data_, 1);
    test->NotifyExitSync();
    sleep(1);
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

/*
 * @tc.name: testThread005
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread005, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread> test = std::make_unique<TestThread>(0, false, TestRun03);
    ThreadStatus status = test->Start("test_thread_05", THREAD_PROI_LOW, 1024);
    EXPECT_EQ(status == ThreadStatus::OK, true);

    pthread_t thread = test->GetThread();

    // pthread_equal return non-zero if equal
    EXPECT_EQ(pthread_equal(thread , -1) != 0, (test->IsRunning() ? false : true));

    // ReadyToWork return false, RUN will not be called!
    EXPECT_EQ(test->priority_, DEFAULT_PRIO);
    EXPECT_EQ(test->name_, DEFAULT_THREAD_NAME);

    EXPECT_EQ(test->data_, 0);
    test->NotifyExitSync();
    sleep(1);
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

/*
 * @tc.name: testThread006
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread006, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread> test = std::make_unique<TestThread>(0, true, TestRun03);
    ThreadStatus status = test->Start("test_thread_06", THREAD_PROI_LOW, 1024);

    EXPECT_EQ(status == ThreadStatus::OK, true);

    sleep(1); // let the new thread has chance to run

    // pthread_equal return non-zero if equal, RUN return false,may exit already
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));

    // ReadyToWork return true, RUN will be called!
    EXPECT_EQ(test->priority_, THREAD_PROI_LOW);
    EXPECT_EQ(test->name_, "test_thread_06");

    EXPECT_GT(test->data_, 10);

    times = 100;
    EXPECT_GT(test->data_, 10);

    sleep(1); // let the new thread has chance to run

    // times > 10, TestRun03 return false, thread exit
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

/*
 * @tc.name: testThread007
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread007, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread> test = std::make_unique<TestThread>(0, true, TestRun03);
    ThreadStatus status = test->Start("", THREAD_PROI_LOW, 0);

    EXPECT_EQ(status == ThreadStatus::OK, true);
    if (test->IsRunning()) {
        status = test->Start("", THREAD_PROI_NORMAL, 1024);
        EXPECT_EQ(status == ThreadStatus::INVALID_OPERATION, true);

        test->NotifyExitSync();
        EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
    }

    sleep(1); // let the new thread has chance to run

    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

/*
 * @tc.name: testThread008
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread008, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread> test = std::make_unique<TestThread>(0, true, TestRun03);

    bool res = test->Thread::ReadyToWork();
    EXPECT_EQ(res, true);

    ThreadStatus status = test->Start("", THREAD_PROI_NORMAL, 1024);
    EXPECT_EQ(status == ThreadStatus::OK, true);

    sleep(1);
    test->NotifyExitAsync();

    sleep(1); // let the new thread has chance to run
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

class TestThread2 : public OHOS::Thread {
public:
    TestThread2(const int data, ThreadRunFunc runFunc)
        : data_(data), priority_(DEFAULT_PRIO), name_(DEFAULT_THREAD_NAME), runFunc_(runFunc)
        {};

    TestThread2() = delete;
    ~TestThread2() {}

    int data_;
    int priority_;
    std::string name_;
protected:
    bool Run() override;

private:
    ThreadRunFunc runFunc_;
};

bool TestThread2::Run()
{
    priority_ = getpriority(PRIO_PROCESS, 0);
    char threadName[MAX_THREAD_NAME_LEN + 1] = {0};
    prctl(PR_GET_NAME, threadName, 0, 0);
    name_ = threadName;

    if (runFunc_ != nullptr) {
        return (*runFunc_)(data_);
    }

    return false;
}

/*
 * @tc.name: testThread009
 * @tc.desc: ThreadTest
 */
HWTEST_F(UtilsThreadTest, testThread009, TestSize.Level0)
{
    times = 0;
    std::unique_ptr<TestThread2> test = std::make_unique<TestThread2>(0, TestRun03);

    bool res = test->ReadyToWork();
    EXPECT_EQ(res, true);

    ThreadStatus status = test->Start("", THREAD_PROI_NORMAL, 1024);
    EXPECT_EQ(status == ThreadStatus::OK, true);

    sleep(1);
    test->NotifyExitAsync();

    sleep(1); // let the new thread has chance to run
    EXPECT_EQ(pthread_equal(test->GetThread(), -1) != 0, (test->IsRunning() ? false : true));
}

constexpr int WAIT_SECONDS = 5;

class SelfNotifyThread : public OHOS::Thread {
public:
    SelfNotifyThread() : selfNotifyStatus_(selfNotifyPromise_.get_future()) {}

    ~SelfNotifyThread() {}

    std::future_status WaitForSelfNotifyStatus(ThreadStatus& status)
    {
        std::future_status futureStatus = selfNotifyStatus_.wait_for(std::chrono::seconds(WAIT_SECONDS));
        if (futureStatus == std::future_status::ready) {
            status = selfNotifyStatus_.get();
        }

        return futureStatus;
    }

    void Release()
    {
        released_.store(true);
    }

protected:
    bool Run() override
    {
        if (!selfNotified_.exchange(true)) {
            selfNotifyPromise_.set_value(NotifyExitSync());
        }

        while (!released_.load()) {
            std::this_thread::yield();
        }

        return true;
    }

private:
    std::promise<ThreadStatus> selfNotifyPromise_;
    std::future<ThreadStatus> selfNotifyStatus_;
    std::atomic<bool> selfNotified_ {false};
    std::atomic<bool> released_ {false};
};

/*
 * @tc.name: testThread010
 * @tc.desc: test NotifyExitSync called inside Run of the same thread.
 */
HWTEST_F(UtilsThreadTest, testThread010, TestSize.Level0)
{
    std::unique_ptr<SelfNotifyThread> test = std::make_unique<SelfNotifyThread>();
    ThreadStatus status = test->Start("test_thread_010", THREAD_PROI_NORMAL, 0);
    ASSERT_EQ(status == ThreadStatus::OK, true);

    // 1. NotifyExitSync() inside Run() is rejected, and the thread keeps running
    ThreadStatus selfNotifyStatus = ThreadStatus::UNKNOWN_ERROR;
    if (test->WaitForSelfNotifyStatus(selfNotifyStatus) != std::future_status::ready) {
        test.release(); // Keep the object alive for the thread which has not returned from Run()
        FAIL() << "NotifyExitSync() inside Run() did not return.";
    }
    EXPECT_EQ(selfNotifyStatus == ThreadStatus::WOULD_BLOCK, true);
    EXPECT_FALSE(test->IsExitPending());
    EXPECT_TRUE(test->IsRunning());

    // 2. The thread is still stopped by NotifyExitSync() from another thread
    test->Release();
    status = test->NotifyExitSync();
    EXPECT_EQ(status == ThreadStatus::OK, true);
    EXPECT_FALSE(test->IsRunning());
}

class ExitAtOnceThread : public OHOS::Thread {
protected:
    bool Run() override
    {
        return false;
    }
};

/*
 * @tc.name: testThread011
 * @tc.desc: test NotifyExitSync called while the thread is leaving by itself.
 */
HWTEST_F(UtilsThreadTest, testThread011, TestSize.Level0)
{
    constexpr int LOOP_TIMES = 64;
    for (int i = 0; i < LOOP_TIMES; ++i) {
        // 1. Run() returns false at once, so the thread leaves by itself while NotifyExitSync() is called
        std::unique_ptr<ExitAtOnceThread> test = std::make_unique<ExitAtOnceThread>();
        ThreadStatus status = test->Start("test_thread_011", THREAD_PROI_NORMAL, 0);
        ASSERT_EQ(status == ThreadStatus::OK, true);

        // 2. NotifyExitSync() from another thread is never mistaken for a call from Run()
        status = test->NotifyExitSync();
        EXPECT_EQ(status == ThreadStatus::OK, true) << "loop: " << i;
        EXPECT_FALSE(test->IsRunning());
    }
}

class KeepRunningThread : public OHOS::Thread {
protected:
    bool Run() override
    {
        return true;
    }
};

/*
 * @tc.name: testThread012
 * @tc.desc: test NotifyExitSync of other threads called concurrently with Start.
 */
HWTEST_F(UtilsThreadTest, testThread012, TestSize.Level0)
{
    constexpr int NOTIFY_TIMES = 4;
    std::unique_ptr<KeepRunningThread> test = std::make_unique<KeepRunningThread>();
    std::promise<void> startNotify;
    std::shared_future<void> startNotifyReady = startNotify.get_future().share();
    std::vector<ThreadStatus> statuses(NOTIFY_TIMES, ThreadStatus::UNKNOWN_ERROR);
    std::vector<std::thread> notifiers;
    for (int i = 0; i < NOTIFY_TIMES; ++i) {
        notifiers.emplace_back([&test, &startNotifyReady, &statuses, i]() {
            startNotifyReady.wait();
            statuses[i] = test->NotifyExitSync();
        });
    }

    // 1. NotifyExitSync() of other threads is called concurrently with Start()
    startNotify.set_value();
    ThreadStatus status = test->Start("test_thread_012", THREAD_PROI_NORMAL, 0);
    EXPECT_EQ(status == ThreadStatus::OK, true);

    // 2. Stop the thread, and all callers of NotifyExitSync() return OK
    status = test->NotifyExitSync();
    EXPECT_EQ(status == ThreadStatus::OK, true);
    for (auto& notifier : notifiers) {
        notifier.join();
    }
    for (int i = 0; i < NOTIFY_TIMES; ++i) {
        EXPECT_EQ(statuses[i] == ThreadStatus::OK, true) << "notifier: " << i;
    }
    EXPECT_FALSE(test->IsRunning());
}

}  // namespace
}  // namespace OHOS