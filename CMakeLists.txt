cmake_minimum_required(VERSION 3.30)
project(
  naoutf
  LANGUAGES CXX
  VERSION 0.1.0)

option(NAOUTF_TESTS "Test." ${PROJECT_IS_TOP_LEVEL})

set(NAOUTF_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/lib/CharWidth.cpp
                   ${CMAKE_CURRENT_SOURCE_DIR}/lib/GraphemeBreak.cpp)

set(NAOUTF_LIB_FLAGS)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
  set(NAOUTF_LIB_WARNING_FLAGS
      -Wall
      -Wextra
      -Wpedantic
      -Wold-style-cast
      -Wundef
      -Wredundant-decls
      -Wwrite-strings
      -Wpointer-arith
      -Wcast-qual
      -Wformat=2
      -Wno-format-nonliteral
      -Wmissing-include-dirs
      -Wcast-align
      -Wdisabled-optimization
      -Woverloaded-virtual
      -Wconversion
      -Wdouble-promotion
      -Wtrampolines
      -Wzero-as-null-pointer-constant
      -Wuseless-cast
      -Wvector-operation-performance
      -Wshadow
      -Wnull-dereference)
  set(NAOUTF_LIB_FLAGS -fno-exceptions -fno-rtti)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  set(NAOUTF_LIB_WARNING_FLAGS
      -Wall
      -Wextra
      -Wpedantic
      -Wconversion
      -Wundef
      -Wdeprecated
      -Wweak-vtables
      -Wshadow
      -Wno-gnu-zero-variadic-macro-arguments
      -Wzero-as-null-pointer-constant)
  set(NAOUTF_LIB_FLAGS -fno-exceptions -fno-rtti)
else()
  set(NAOUTF_LIB_WARNING_FLAGS "")
endif()

add_library(naoutf STATIC ${NAOUTF_SOURCES})
add_library(naoutf::naoutf ALIAS naoutf)
target_include_directories(
  naoutf PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
                $<INSTALL_INTERFACE:include>)
target_compile_features(naoutf PUBLIC cxx_std_17)
target_include_directories(naoutf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)
target_include_directories(naoutf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gen2)
target_compile_options(naoutf PRIVATE ${NAOUTF_LIB_WARNING_FLAGS}
                                      ${NAOUTF_LIB_FLAGS})

if(NAOUTF_TESTS)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

  include(FetchContent)

  FetchContent_Declare(
    fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt
    GIT_TAG 12.2.1)
  FetchContent_MakeAvailable(fmt)

  add_executable(libnaoutf_test ${CMAKE_CURRENT_SOURCE_DIR}/test/Main.cpp)
  target_link_libraries(libnaoutf_test PRIVATE naoutf)
  target_compile_options(libnaoutf_test PRIVATE ${NAOUTF_LIB_WARNING_FLAGS}
                                                ${NAOUTF_LIB_FLAGS})
  target_link_libraries(libnaoutf_test PRIVATE fmt::fmt)

  enable_testing()

  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest
    GIT_TAG v1.18.0)
  FetchContent_MakeAvailable(googletest)

  add_executable(libnaoutf_unittests
                 ${CMAKE_CURRENT_SOURCE_DIR}/unittests/GraphemeBreakTest.cpp)
  target_compile_definitions(
    libnaoutf_unittests
    PRIVATE UNICODE_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/unicode/")
  target_link_libraries(libnaoutf_unittests PRIVATE naoutf GTest::gtest_main)
  target_include_directories(libnaoutf_unittests
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/gen2
  )
  include(GoogleTest)
  gtest_discover_tests(libnaoutf_unittests)
endif()
