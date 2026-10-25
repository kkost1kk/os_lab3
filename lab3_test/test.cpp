#include "pch.h"
#include "lab3.h"

class MarkerLabTest : public ::testing::Test {
protected:
    void SetUp() override {
        InitializeCriticalSection(&cs);
        startEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
        for (int i = 0; i < 64; i++) {
            continueEvents[i] = NULL;
            stopEvents[i] = NULL;
            stoppedEvents[i] = NULL;
            threads[i] = NULL;
        }
    }

    void TearDown() override {
        for (int i = 0; i < count; i++) {
            if (threads[i] != NULL) {
                SetEvent(stopEvents[i]);
                WaitForSingleObject(threads[i], INFINITE);
                CloseHandle(threads[i]);
                threads[i] = NULL;
            }
            if (continueEvents[i] != NULL) CloseHandle(continueEvents[i]);
            if (stopEvents[i] != NULL) CloseHandle(stopEvents[i]);
            if (stoppedEvents[i] != NULL) CloseHandle(stoppedEvents[i]);
        }
        if (startEvent != NULL) CloseHandle(startEvent);
        DeleteCriticalSection(&cs);
        if (arr != nullptr) {
            delete[] arr;
            arr = nullptr;
        }
    }

    void InitThreadEvents(int idx) {
        continueEvents[idx] = CreateEvent(NULL, FALSE, FALSE, NULL);
        stopEvents[idx] = CreateEvent(NULL, FALSE, FALSE, NULL);
        stoppedEvents[idx] = CreateEvent(NULL, FALSE, FALSE, NULL);
    }
};

TEST_F(MarkerLabTest, SingleThreadMarksAndClearsArray) {
    size = 5;
    count = 1;
    arr = new int[size]();

    InitThreadEvents(0);
    ThreadData data{ 1 };
    threads[0] = CreateThread(NULL, 0, marker, &data, 0, NULL);
    ASSERT_NE(threads[0], nullptr);

    SetEvent(startEvent);

    DWORD waitRes = WaitForSingleObject(stoppedEvents[0], 5000);
    EXPECT_EQ(waitRes, WAIT_OBJECT_0);

    bool hasOnes = false;
    for (int i = 0; i < size; i++) {
        if (arr[i] == 1) {
            hasOnes = true;
            break;
        }
    }
    EXPECT_TRUE(hasOnes);

    SetEvent(stopEvents[0]);
    WaitForSingleObject(threads[0], INFINITE);
    CloseHandle(threads[0]);
    threads[0] = NULL;

    for (int i = 0; i < size; i++) {
        EXPECT_EQ(arr[i], 0);
    }
}

TEST_F(MarkerLabTest, MultipleThreadsMutualExclusion) {
    size = 10;
    count = 3;
    arr = new int[size]();

    ThreadData data[3];
    for (int i = 0; i < count; i++) {
        InitThreadEvents(i);
        data[i].number = i + 1;
        threads[i] = CreateThread(NULL, 0, marker, &data[i], 0, NULL);
        ASSERT_NE(threads[i], nullptr);
    }

    SetEvent(startEvent);

    DWORD waitRes = WaitForMultipleObjects(count, stoppedEvents, TRUE, 5000);
    EXPECT_EQ(waitRes, WAIT_OBJECT_0);

    for (int i = 0; i < size; i++) {
        EXPECT_GE(arr[i], 0);
        EXPECT_LE(arr[i], count);
    }
}

TEST_F(MarkerLabTest, ThreadContinuesAfterArrayFreed) {
    size = 1;
    count = 2;
    arr = new int[size]();

    ThreadData data[2];
    for (int i = 0; i < count; i++) {
        InitThreadEvents(i);
        data[i].number = i + 1;
        threads[i] = CreateThread(NULL, 0, marker, &data[i], 0, NULL);
        ASSERT_NE(threads[i], nullptr);
    }

    SetEvent(startEvent);

    DWORD waitRes = WaitForMultipleObjects(count, stoppedEvents, TRUE, 5000);
    EXPECT_EQ(waitRes, WAIT_OBJECT_0);

    int winner = arr[0];
    int loser = (winner == 1) ? 2 : 1;

    SetEvent(stopEvents[winner - 1]);
    WaitForSingleObject(threads[winner - 1], INFINITE);
    CloseHandle(threads[winner - 1]);
    threads[winner - 1] = NULL;

    EXPECT_EQ(arr[0], 0);

    SetEvent(continueEvents[loser - 1]);
    waitRes = WaitForSingleObject(stoppedEvents[loser - 1], 5000);
    EXPECT_EQ(waitRes, WAIT_OBJECT_0);

    EXPECT_EQ(arr[0], loser);
}
