cmake_minimum_required(VERSION 4.5)
project(hpc_llvm)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find installed LLVM and Clang libraries
find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

include_directories(${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

add_executable(llvm_tool
  llvm_tool.cpp
)

target_include_directories(llvm_tool
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(llvm_tool
  PRIVATE
  clangTooling
  clangBasic
  clangASTMatchers
  clangRewrite
)
