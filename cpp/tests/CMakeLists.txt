include(FetchContent)

FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(monitor_tests
  test_event_parser.cpp
  test_event_validator.cpp
  test_event_queue.cpp
  test_aggregator.cpp
  test_alert_engine.cpp
)

target_link_libraries(monitor_tests PRIVATE monitor_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(monitor_tests)
