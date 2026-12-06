/*
    This is a test file for running library specific tests.
    This file uses google test, so you need to install googletest (gtest) on your system.
*/

#include <core>

#include <gtest/gtest.h>

TEST(Orchestrator, FirstTest) {
    EXPECT_EQ(4 + 4, 8);
}

TEST(Orchestrator, NotInitialized) {
    EXPECT_FALSE(false);
    Orchestrator orchestrator;

    EXPECT_FALSE(orchestrator.isInitialized());
}

TEST(Core, ExposesDataCollector) {
    DataCollector collector;
    EXPECT_EQ(collector.getState(), DataCollector::Idle);
}