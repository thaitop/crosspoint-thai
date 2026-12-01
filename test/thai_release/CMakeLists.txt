add_executable(ThaiReleaseTest ThaiReleaseTest.cpp)

target_include_directories(ThaiReleaseTest PRIVATE ../../src)

target_link_libraries(ThaiReleaseTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(ThaiReleaseTest)
