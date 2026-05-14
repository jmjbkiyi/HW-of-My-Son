# CMakeLists.txt —— 遥感数据智能处理与分析系统
#
# 【白话理解 CMake】
# CMake 是一个"跨平台构建工具"——你写一份 CMakeLists.txt，
# CMake 帮你在 Windows 上生成 Visual Studio 工程、
# 在 Linux 上生成 Makefile、在 macOS 上生成 Xcode 工程。
#
# 没有 CMake 时，你需要：
#   - Linux: 手写 Makefile（语法复杂,容易出错）
#   - Windows: 手动配置 VS 工程
#   - macOS: 又是另一套
# CMake 统一了这一切——"一次编写,到处构建"。
#
# 【CMake 最低版本要求】
# cmake_minimum_required 声明本工程需要的最低 CMake 版本。
# VERSION 3.10 是一个相对保守的选择，兼容大多数 Linux 发行版的默认版本。
# 如果使用更现代的特性（如 FetchContent），可能需要 3.14+。
cmake_minimum_required(VERSION 3.10)

# 项目名称和使用的编程语言
# project() 设置了项目名称，同时告诉 CMake 这个项目使用 C++。
# 项目名称会用在生成的解决方案文件名中。
project(RemoteSensingSystem LANGUAGES CXX)

# C++ 标准设置
# C++17 提供了我们代码中用到的关键特性：
#   - std::make_unique（C++14 起有，C++17 全面支持）
#   - std::optional（C++17）
#   - if constexpr（C++17）
#   - 结构化绑定（C++17）
# 设置 CXX_STANDARD 17 要求编译器至少支持 C++17。
# CXX_STANDARD_REQUIRED ON 表示"如果编译器不支持 C++17，直接报错"。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# 禁用编译器特有的扩展（保证代码的可移植性）
set(CMAKE_CXX_EXTENSIONS OFF)

# 收集源文件
# 将所有 .cpp 源文件列在这里。
# 注意：模板类（Pixel.h, DataManager.h, Algorithms.h, DataExporter.h）
# 是 header-only 的（全部实现在头文件中），不需要编译。
# RasterData.cpp 虽然继承自 DataObject，但它是独立编译单元的中间基类。
set(SOURCES
    src/DataObject.cpp
    src/RasterData.cpp
    src/SatelliteImage.cpp
    src/PointCloudData.cpp
    src/main.cpp
)

# 创建可执行文件
# add_executable 告诉 CMake：把这些源文件编译链接成一个可执行程序。
# 第一个参数是最终生成的可执行文件名称。
add_executable(remote_sensing ${SOURCES})

# 包含头文件搜索路径
# target_include_directories 告诉编译器去哪里找 #include 的头文件。
# ${CMAKE_CURRENT_SOURCE_DIR}/src 表示项目根目录下的 src 文件夹。
# 这样代码中写 #include "Pixel.h" 就能正确找到 src/Pixel.h。
target_include_directories(remote_sensing PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# 编译选项
# -Wall: 启用所有常见警告（Warn all）
# -Wextra: 启用额外警告
# -Wpedantic: 严格遵循 C++ 标准（拒绝编译器扩展）
# PRIVATE 表示这些选项只对这个 target 生效，不会传给依赖它的其他 target。
target_compile_options(remote_sensing PRIVATE -Wall -Wextra -Wpedantic)

# 输出编译配置摘要
message(STATUS "========================================")
message(STATUS "  遥感数据处理系统 - 构建配置")
message(STATUS "  C++ 标准: C++${CMAKE_CXX_STANDARD}")
message(STATUS "  源文件: ${SOURCES}")
message(STATUS "  可执行文件: remote_sensing")
message(STATUS "========================================")
