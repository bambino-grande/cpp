#include "scheduler.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace testing;

struct AddNumber {
    float add(float a) const {
        return a + number;
    }
    float number;
};

TEST(SchedulerTest, ZeroArgumentTask) {
    TTaskScheduler sched;
    auto id = sched.add([] { return 123; });
    ASSERT_THAT(sched.getResult<int>(id), Eq(123));
}

TEST(SchedulerTest, OneArgumentValue) {
    TTaskScheduler sched;
    auto id = sched.add([](int x) { return x + 5; }, 10);
    ASSERT_THAT(sched.getResult<int>(id), Eq(15));
}

TEST(SchedulerTest, OneArgumentFuture) {
    TTaskScheduler sched;
    auto id1 = sched.add([] { return 7; });
    auto id2 = sched.add([](int x) { return x * 3; },
                         sched.getFutureResult<int>(id1));
    ASSERT_THAT(sched.getResult<int>(id2), Eq(21));
}

TEST(SchedulerTest, TwoArgumentValue) {
    TTaskScheduler sched;
    auto id = sched.add([](int a, int b) { return a - b; }, 20, 8);
    ASSERT_THAT(sched.getResult<int>(id), Eq(12));
}

TEST(SchedulerTest, MixedArguments) {
    TTaskScheduler sched;
    auto id1 = sched.add([] { return 4; });
    auto id2 = sched.add([](int a, int b) { return a * b; },
                         sched.getFutureResult<int>(id1),
                         6);
    ASSERT_THAT(sched.getResult<int>(id2), Eq(24));
}

TEST(SchedulerTest, MemberFunction) {
    AddNumber obj{.number = 2};
    TTaskScheduler sched;
    auto id1 = sched.add([] { return 5.f; });
    auto id2 = sched.add(&AddNumber::add, obj,
                         sched.getFutureResult<float>(id1));
    ASSERT_THAT(sched.getResult<float>(id2), FloatEq(7.f));
}

TEST(SchedulerTest, ExecuteAll) {
    TTaskScheduler sched;
    auto id1 = sched.add([] { return 2; });
    auto id2 = sched.add([](int x) { return x + 1; },
                         sched.getFutureResult<int>(id1));
    auto id3 = sched.add([](int x) { return x * 5; },
                         sched.getFutureResult<int>(id2));
    sched.executeAll();
    ASSERT_THAT(sched.getResult<int>(id3), Eq(15));
}
