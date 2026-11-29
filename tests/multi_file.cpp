#include "dsm/dsm.hpp"

#include <gtest/gtest.h>

TEST(HeaderOnly, LinksFromTwoSourceFiles)
{
    EXPECT_STREQ(" - Info - ", Log::LevelToStr(Log::eInfo));
}
