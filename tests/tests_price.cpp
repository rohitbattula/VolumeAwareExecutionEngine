//
// Created by rohit on 9/1/26.
//
#include <gtest/gtest.h>

#include "slipstream/price.h"

TEST(PriceTest, ParsesIntegerPrice)
{
    EXPECT_EQ(parsePrice("100"), 1'000'000);
}

TEST(PriceTest, ParsesOneDecimalPlace)
{
    EXPECT_EQ(parsePrice("100.1"), 1'001'000);
}

TEST(PriceTest, ParsesTwoDecimalPlaces)
{
    EXPECT_EQ(parsePrice("87.37"), 873'700);
}

TEST(PriceTest, ParsesFourDecimalPlaces)
{
    EXPECT_EQ(parsePrice("100.1234"), 1'001'234);
}

TEST(PriceTest, RejectsMoreThanFourDecimalPlaces)
{
    EXPECT_THROW(
        parsePrice("100.12345"),
        std::exception
    );
}
