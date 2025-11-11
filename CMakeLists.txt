cmake_minimum_required(VERSION 3.16)
project(aetherdb CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Boost REQUIRED COMPONENTS system)
find_library(LMDB_LIBRARY lmdb)
add_executable(aetherdb
  src/main.cpp
)
target_include_directories(aetherdb PRIVATE ${Boost_INCLUDE_DIRS} src)
target_link_libraries(aetherdb PRIVATE ${Boost_LIBRARIES} ${LMDB_LIBRARY})
