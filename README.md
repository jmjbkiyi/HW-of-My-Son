# 遥感数据智能处理与分析系统

## 项目简介

本项目是一个基于 C++ 的遥感数据智能处理与分析系统，实现了多光谱卫星影像处理、LIDAR 点云数据管理、遥感指数计算等核心功能。系统采用面向对象设计，充分利用 C++ 的模板、多态、智能指针等特性。

## 功能特性

### 核心功能
- **Pixel<T> 模板类**：支持多光谱像素点，重载全部算术运算符（+、-、*、/、+=、-=、*=、/=）和比较运算符
- **DataObject 抽象基类**：定义统一数据接口（display、clone、exportData、getSize）
- **SatelliteImage 多光谱卫星影像**：三维数据存储（波段×行×列），影像算术运算，统计信息
- **PointCloudData 点云数据**：三维点集合管理，统计信息，包围盒计算
- **遥感指数计算**：NDVI（归一化植被指数）、NDWI（归一化水体指数）、EVI（增强植被指数）
- **DataManager<T> 模板管理类**：基于 STL 容器的数据统一管理，支持增删查改
- **DataExporter 友元导出类**：多种格式导出（控制台、文本报告、CSV、XYZ）

### 扩展功能
- **智能指针内存管理**：使用 shared_ptr/unique_ptr 实现自动内存管理
- **异常处理机制**：全面的异常检测与处理（索引越界、除零保护、文件错误等）
- **文件序列化**：影像和点云数据的保存与加载
- **CMake 项目管理**：跨平台构建支持

## 项目结构

```
├── src/                     # 源代码目录
│   ├── Pixel.h              # 像素模板类
│   ├── DataObject.h         # 数据抽象基类
│   ├── DataObject.cpp       # 基类实现
│   ├── RasterData.h         # 栅格数据基类
│   ├── RasterData.cpp       # 栅格数据实现
│   ├── SatelliteImage.h     # 多光谱卫星影像
│   ├── SatelliteImage.cpp   # 卫星影像实现
│   ├── PointCloudData.h     # LIDAR 点云数据
│   ├── PointCloudData.cpp   # 点云数据实现
│   ├── DataManager.h        # 模板数据管理类
│   ├── DataExporter.h       # 数据导出友元类
│   ├── Algorithms.h         # 遥感算法命名空间
│   └── main.cpp             # 测试与演示程序
├── report/                  # 报告文档目录
│   ├── 设计文档.pdf
│   ├── 类图.png
│   └── 运行截图.png
├── CMakeLists.txt           # CMake 构建配置
└── README.md                # 项目说明文档
```

## 构建与运行

### 方式一：g++ 直接编译

```bash
cd src
g++ -std=c++17 -Wall -o main *.cpp
./main
```

### 方式二：CMake 构建（推荐）

```bash
mkdir build && cd build
cmake ..
make
./remote_sensing
```

## 技术栈

- **语言**：C++17
- **构建工具**：CMake 3.10+
- **标准库**：STL（vector、map、string、memory、algorithm等）
- **设计模式**：模板方法模式、友元模式、命名空间封装

## 类层次结构

```
DataObject (抽象基类)
├── RasterData (栅格数据中间层)
│   └── SatelliteImage (多光谱卫星影像)
└── PointCloudData (LIDAR 点云数据)

辅助类/命名空间：
├── Pixel<T> (像素模板)
├── DataManager<T> (数据管理)
├── DataExporter (数据导出)
└── RemoteSensingAlgorithms (遥感算法命名空间)
```
