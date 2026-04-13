cmake_minimum_required(VERSION 3.10)
project(MapServer)

# 设置 C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 默认设置为调试模式
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# 添加 Crow 库的头文件
include_directories(crow/include)

# 添加 pugixml 库的头文件
include_directories(pugixml/src)

# 调试模式编译选项
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0 -Wall -g -ggdb")

# 发布模式编译选项，开启 -O3 和 -march=native
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -Wall -march=native")

# 添加可执行文件，并指定源文件
add_executable(MapServer main.cpp distance.cpp graph.cpp osm_parser.cpp quadtree.cpp subwaygraph.cpp busgraph.cpp)

# 链接 pugixml 库
target_link_libraries(MapServer pugixml)
