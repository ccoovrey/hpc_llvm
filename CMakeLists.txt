cmake_minimum_required(VERSION 4.5)
project(hello-world)

# Find installed LLVM and Clang libraries
find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

include_directories(${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

add_executable(hello
  hello.cpp
)

target_include_directories(hello
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(hello                                                        
  PRIVATE                                                                                     
  clangTooling                                                                                
  clangBasic                                                                                  
  clangASTMatchers                                                                            
)                                                                                           
