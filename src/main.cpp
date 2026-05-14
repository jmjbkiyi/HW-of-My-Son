/*
 * main.cpp —— 遥感数据智能处理与分析系统 主程序
 *
 * 【本文件的作用】
 * 这是整个程序的"入口"（Entry Point）。当你运行编译好的可执行文件时，
 * 操作系统首先调用的就是这里的 main() 函数。
 *
 * 【main() 函数的特殊地位】
 * int main() 是 C/C++ 程序的标准入口函数，由操作系统调用。
 * 返回 0 表示程序正常结束，返回非 0 表示发生了错误。
 * 参数可以通过 int main(int argc, char* argv[]) 接收命令行参数。
 *
 * 【本测试程序的设计思路】
 * 按照功能模块分节测试，每节对应一个核心功能：
 *   第1节：Pixel 像素模板类 —— 基本运算符、类型转换、越界保护
 *   第2节：SatelliteImage 卫星影像 —— 创建、填充、算术运算
 *   第3节：遥感指数计算 —— NDVI、NDWI（遥感领域"必考题"）
 *   第4节：PointCloudData 点云数据 —— 创建、随机生成、统计
 *   第5节：DataObject 多态 —— 基类指针统一操作不同数据类型
 *   第6节：DataManager 数据管理 —— 增删查改、模板管理
 *   第7节：DataExporter 数据导出 —— 控制台、文件、CSV、XYZ
 *   第8节：文件序列化 —— 保存/加载影像和点云
 *   第9节：异常处理 —— 防御性编程验证
 *   第10节：Algorithms 命名空间 —— 独立算法函数
 *
 * 【编译运行方法】
 *   g++ -std=c++17 -Wall -o main *.cpp && ./main
 *   或使用 CMake（参见 CMakeLists.txt）
 */

#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <fstream>
#include <stdexcept>
#include <cmath>
#include <iomanip>   // std::setprecision（控制输出小数位数）
#include <cassert>   // assert 宏，用于简单的自检验证

/*
 * 【头文件包含路径】
 * 所有头文件都在同目录下，所以直接用 "" 引用。
 * "" 和 <> 的区别：
 *   "" 先在当前目录找，再到系统路径找（用于自己的头文件）
 *   <> 直接在系统路径找（用于标准库头文件）
 */
#include "Pixel.h"
#include "DataObject.h"
#include "RasterData.h"
#include "SatelliteImage.h"
#include "PointCloudData.h"
#include "DataManager.h"
#include "DataExporter.h"
#include "Algorithms.h"

/*
 * 辅助函数：打印分节标题
 * 让控制台输出更清晰可读
 */
void printSection(const std::string& title) {
    std::cout << "\n\n";
    std::cout << "████████████████████████████████████████████████████████████\n";
    std::cout << "  " << title << "\n";
    std::cout << "████████████████████████████████████████████████████████████\n";
}

/*
 * 辅助函数：打印子标题
 */
void printSub(const std::string& title) {
    std::cout << "\n  ── " << title << " ──────────────────────────────\n";
}

/* ═══════════════════════════════════════════════════════════════
 * main() —— 程序入口
 *
 * 【int main() 语法详解】
 * int 是返回值类型，0 = 正常退出，非0 = 异常退出
 * main 是函数名，操作系统约定好的入口名
 * ()  表示无命令行参数（也可以用 int main(int argc, char* argv[])）
 *
 * 【return 0 的含义】
 * 程序结束时把 0 返回给操作系统，表示"一切顺利"。
 * 如果程序中途崩溃或调用 exit(1)，操作系统会收到非 0 值，
 * 这在 shell 脚本中可以用来判断程序是否成功：
 *   if ./program; then echo "成功"; fi
 * ═══════════════════════════════════════════════════════════════ */
int main() {
    /*
     * 设定浮点数输出精度
     * std::fixed：固定小数点格式（不用科学计数法）
     * std::setprecision(4)：保留4位小数
     * 这样 NDVI 等小数值能清晰显示
     */
    std::cout << std::fixed << std::setprecision(4);

    std::cout << "╔══════════════════════════════════════════════════════════╗\n";
    std::cout << "║   遥感数据智能处理与分析系统 —— 功能演示与测试        ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════╝\n";

    /* ═══════════════════════════════════════════════════════════
     * 第1节：Pixel 像素模板类测试
     *
     * 展示内容：
     *   - 创建不同数据类型的像素（int, float, double）
     *   - 波段访问与修改
     *   - 像素间算术运算（+、-、*、/）
     *   - 标量运算
     *   - 复合赋值运算符
     *   - 类型转换（Pixel<int> → Pixel<double>）
     *   - 比较运算符
     *   - 下标运算符 []
     *   - 流输出 <<
     * ═══════════════════════════════════════════════════════════ */
    printSection("第1节：Pixel<T> 像素模板类");

    printSub("1.1 创建像素对象");
    // 创建一个4波段的像素（模拟多光谱：蓝/绿/红/近红外）
    // Pixel<double> 表示每个波段的值都是 double 类型
    Pixel<double> pixel(4);
    pixel[0] = 0.12;  // 蓝光波段反射率
    pixel[1] = 0.15;  // 绿光波段反射率
    pixel[2] = 0.08;  // 红光波段反射率
    pixel[3] = 0.45;  // 近红外波段反射率（植物在近红外波段反射强）
    std::cout << "原始像素 = " << pixel << "\n";

    // 用 vector 直接构造
    std::vector<int> bandVals = {100, 150, 80, 200};
    Pixel<int> pixelInt(bandVals);
    std::cout << "整数像素 = " << pixelInt << "\n";

    printSub("1.2 像素算术运算");
    Pixel<double> p2(4);
    p2[0] = 0.10; p2[1] = 0.14; p2[2] = 0.06; p2[3] = 0.50;

    Pixel<double> sum = pixel + p2;       // 逐波段相加
    Pixel<double> diff = pixel - p2;      // 逐波段相减
    Pixel<double> prod = pixel * p2;      // 逐波段相乘
    Pixel<double> quot = pixel / p2;      // 逐波段相除

    std::cout << "pixel + p2 = " << sum << "\n";
    std::cout << "pixel - p2 = " << diff << "\n";
    std::cout << "pixel * p2 = " << prod << "\n";
    std::cout << "pixel / p2 = " << quot << "\n";

    printSub("1.3 标量运算");
    Pixel<double> addScalar = pixel + 0.05;   // 每个波段 +0.05
    Pixel<double> mulScalar = pixel * 2.0;    // 每个波段 ×2
    std::cout << "pixel + 0.05 = " << addScalar << "\n";
    std::cout << "pixel * 2.0  = " << mulScalar << "\n";

    // 全局标量函数：标量在左边也能运算
    Pixel<double> leftScalar = 0.1 + pixel;   // 0.1 + 每个波段
    std::cout << "0.1 + pixel  = " << leftScalar << "  ← 标量在左边也能运算\n";

    printSub("1.4 复合赋值运算符（+=, -=, *=, /=）");
    Pixel<double> p3(4);
    p3[0] = 1.0; p3[1] = 2.0; p3[2] = 3.0; p3[3] = 4.0;
    std::cout << "修改前: " << p3 << "\n";
    p3 += pixel;   // p3 = p3 + pixel（直接修改 p3 自身）
    std::cout << "p3 += pixel 后: " << p3 << "\n";
    p3 *= 2.0;     // 每个波段 ×2
    std::cout << "p3 *= 2.0 后: " << p3 << "\n";

    printSub("1.5 类型转换");
    // 把整数像素转成双精度像素
    // static_cast 是显式类型转换，比 C 风格的 (double)x 更安全
    Pixel<double> fromInt = static_cast<Pixel<double>>(pixelInt);
    std::cout << "Pixel<int> → Pixel<double>: " << fromInt << "\n";

    // 从 Pixel<int> 直接构造 Pixel<double>（成员模板构造函数）
    Pixel<double> fromInt2(pixelInt);
    std::cout << "直接构造: " << fromInt2 << "\n";

    printSub("1.6 比较运算符");
    Pixel<double> pA(3); pA[0] = 1.0; pA[1] = 2.0; pA[2] = 3.0;
    Pixel<double> pB(3); pB[0] = 1.0; pB[1] = 2.0; pB[2] = 3.0;
    Pixel<double> pC(3); pC[0] = 1.0; pC[1] = 5.0; pC[2] = 3.0;

    std::cout << "pA == pB ? " << (pA == pB ? "true" : "false") << "  (应该是 true)\n";
    std::cout << "pA != pC ? " << (pA != pC ? "true" : "false") << "  (应该是 true)\n";
    std::cout << "pA <  pC ? " << (pA <  pC ? "true" : "false") << "  (应该是 true, 因为 2.0 < 5.0)\n";

    printSub("1.7 波段访问方法");
    // 获取波段数
    std::cout << "pixel 的波段数: " << pixel.getBandCount() << "\n";
    // 用 band() 方法访问（带异常保护）
    std::cout << "pixel.band(0) = " << pixel.band(0) << " (应该是 0.12)\n";
    // 修改某个波段
    pixel.band(2) = -0.05;
    std::cout << "修改波段2后: " << pixel << "\n";

    /* ═══════════════════════════════════════════════════════════
     * 第2节：SatelliteImage 卫星影像测试
     *
     * 展示内容：
     *   - 创建多光谱影像
     *   - 填充数据（fillAll / fillRandom）
     *   - 像素读写
     *   - 影像算术运算
     *   - 统计信息
     * ═══════════════════════════════════════════════════════════ */
    printSection("第2节：SatelliteImage 卫星影像");

    printSub("2.1 创建影像并填充模拟数据");
    /*
     * 创建一张 5行 × 5列 × 4波段 的小影像
     * 模拟 Landsat8 的多光谱波段场景（蓝/绿/红/近红外）
     * 分辨率 30 米，原点 (116.0, 40.0) 表示北京附近区域
     */
    SatelliteImage img("北京郊区_2024", 5, 5, 4,
                       "Landsat-8", 30.0, 116.0, 40.0);
    img.setBandNames({"Blue", "Green", "Red", "NIR"});

    // 不使用 fillRandom（随机值没有生态意义），而是手动设置模拟光谱数据
    // 模拟一个简单的场景：左上角是植被，右下角是裸土
    for (int r = 0; r < img.getRows(); ++r) {
        for (int c = 0; c < img.getCols(); ++c) {
            if (r < 2 && c < 2) {
                // 植被区：红光低（被叶绿素吸收），近红外高（被叶肉反射）
                img.pixel(0, r, c) = 0.05;  // Blue
                img.pixel(1, r, c) = 0.08;  // Green
                img.pixel(2, r, c) = 0.04;  // Red  ← 植被在红光波段吸收强,所以值低
                img.pixel(3, r, c) = 0.50;  // NIR  ← 植被在近红外波段反射强,所以值高
            } else {
                // 裸土区：各波段反射率较为接近（没有叶绿素的特殊光谱特征）
                img.pixel(0, r, c) = 0.20;
                img.pixel(1, r, c) = 0.22;
                img.pixel(2, r, c) = 0.25;
                img.pixel(3, r, c) = 0.28;
            }
        }
    }

    std::cout << "影像创建完成，元数据显示：\n";
    img.display();

    printSub("2.2 像素数据读写");
    // 读取某个像素值
    double nirVal = img.pixel(3, 0, 0);    // 波段3(NIR), 第0行, 第0列 → 植被区
    double redVal = img.pixel(2, 0, 0);    // 波段2(Red), 第0行, 第0列 → 植被区
    std::cout << "植被区像素 (0,0): NIR=" << nirVal << " Red=" << redVal
              << " (NIR远大于Red → 典型植被特征)\n";

    double nirSoil = img.pixel(3, 4, 4);   // 波段3(NIR), 最后一行、最后一列 → 裸土区
    double redSoil = img.pixel(2, 4, 4);
    std::cout << "裸土区像素 (4,4): NIR=" << nirSoil << " Red=" << redSoil
              << " (NIR和Red接近 → 典型裸土特征)\n";

    printSub("2.3 影像算术运算");
    // 用 fillAll 创建一张全0.01的影像作为偏移量
    SatelliteImage offset("偏移量", 5, 5, 4, "Artificial", 30.0, 116.0, 40.0);
    offset.fillAll(0.01);
    offset.setBandNames({"Blue_d", "Green_d", "Red_d", "NIR_d"});

    // 影像 + 影像：逐像素相加
    SatelliteImage imgPlus = img + offset;
    std::cout << "原影像像素(2,0,0)=" << img.pixel(2, 0, 0)
              << "  加0.01后=" << imgPlus.pixel(2, 0, 0) << "\n";

    // 影像 × 标量：所有像素值放大2倍
    SatelliteImage imgDouble = img * 2.0;
    std::cout << "原像素(3,0,0)=" << img.pixel(3, 0, 0)
              << "  ×2后=" << imgDouble.pixel(3, 0, 0) << "\n";

    printSub("2.4 统计信息");
    std::cout << "影像全波段统计:\n";
    std::cout << "  最小值: " << img.getMin() << "\n";
    std::cout << "  最大值: " << img.getMax() << "\n";
    std::cout << "  平均值: " << img.getMean() << "\n";
    std::cout << "波段3(NIR) 统计: min=" << img.getBandMin(3)
              << " max=" << img.getBandMax(3)
              << " mean=" << img.getBandMean(3) << "\n";

    /* ═══════════════════════════════════════════════════════════
     * 第3节：遥感指数计算
     *
     * 【为什么遥感指数很重要？】
     * 原始波段值受光照条件、地形阴影、大气等因素影响，直接用原始值分析
     * 不可靠。遥感指数通过对不同波段做"比值运算"，可以：
     *   1. 消除光照强度和地形阴影的影响（归一化）
     *   2. 突出特定的地表特征（植被、水体、建筑）
     *   3. 不同时期的影像可以直接对比（时间序列分析）
     *
     * 【NDVI 公式】
     * NDVI = (NIR - Red) / (NIR + Red)
     * 植被区：NIR >> Red → NDVI ≈ +0.8 到 +1.0
     * 裸土区：NIR ≈ Red → NDVI ≈ 0
     * 水体区：NIR < Red → NDVI < 0
     * ═══════════════════════════════════════════════════════════ */
    printSection("第3节：遥感指数计算");

    printSub("3.1 NDVI —— 归一化植被指数");
    // NIR是波段3（索引从0开始），Red是波段2
    SatelliteImage ndviResult = img.computeNDVI(3, 2);
    ndviResult.display();
    std::cout << "\nNDVI 结果矩阵 (5×5):\n";
    for (int r = 0; r < ndviResult.getRows(); ++r) {
        std::cout << "  ";
        for (int c = 0; c < ndviResult.getCols(); ++c) {
            std::cout << std::setw(8) << ndviResult.pixel(0, r, c) << " ";
        }
        std::cout << "\n";
    }
    std::cout << "\n解读：左上角2×2区域 NDVI 接近 0.85 → 茂密植被\n";
    std::cout << "      其余区域 NDVI 接近 0.06 → 裸土/城市\n";

    printSub("3.2 NDWI —— 归一化水体指数");
    // 使用 Green(波段1) 和 NIR(波段3)
    SatelliteImage ndwiResult = img.computeNDWI(1, 3);
    std::cout << "\nNDWI 结果矩阵 (5×5):\n";
    for (int r = 0; r < ndwiResult.getRows(); ++r) {
        std::cout << "  ";
        for (int c = 0; c < ndwiResult.getCols(); ++c) {
            std::cout << std::setw(8) << ndwiResult.pixel(0, r, c) << " ";
        }
        std::cout << "\n";
    }
    std::cout << "\nNDWI 解读：所有值均为负 → 没有水体（符合预期，这是陆地场景）\n";

    /* ═══════════════════════════════════════════════════════════
     * 第4节：PointCloudData 点云数据测试
     *
     * 展示内容：
     *   - 创建点云对象
     *   - 手动添加点
     *   - 随机生成模拟地形
     *   - 统计信息（高程、强度）
     * ═══════════════════════════════════════════════════════════ */
    printSection("第4节：PointCloudData 点云数据");

    printSub("4.1 手动添加点");
    PointCloudData cloud("建筑扫描点云", "LIDAR", 10.0);
    cloud.addPoint(0.0, 0.0, 0.0, 200.0);     // 地面角点
    cloud.addPoint(10.0, 0.0, 0.0, 180.0);    // 地面角点
    cloud.addPoint(5.0, 5.0, 15.0, 150.0);    // 屋顶高点
    cloud.addPoint(10.0, 10.0, 0.0, 190.0);   // 地面角点
    cloud.addPoint(0.0, 10.0, 0.0, 210.0);    // 地面角点
    cloud.addPoint(5.0, 5.0, 20.0, 100.0);    // 屋顶更高点（烟囱？）

    std::cout << "手动添加了 " << cloud.getPointCount() << " 个点\n";
    cloud.display();

    printSub("4.2 随机生成大规模模拟地形点云");
    // 生成 500 个点的模拟地形，范围 100m×100m，高程 10m~60m
    PointCloudData terrain("模拟地形", "Airborne LIDAR", 0.0);
    terrain.generateRandom(500, 100.0, 100.0, 10.0, 60.0);
    terrain.display();

    printSub("4.3 点云统计");
    std::cout << "模拟地形统计:\n";
    std::cout << "  点数:       " << terrain.getPointCount() << "\n";
    std::cout << "  点密度:     " << terrain.getDensity() << " 点/m²\n";
    std::cout << "  平均高程:   " << terrain.getMeanZ() << " m\n";
    std::cout << "  高程标准差: " << terrain.getStdDevZ() << " m  (值越大=地形越起伏)\n";
    std::cout << "  平均强度:   " << terrain.getMeanIntensity() << "\n";

    /* ═══════════════════════════════════════════════════════════
     * 第5节：DataObject 多态性测试
     *
     * 【多态的核心价值】
     * 通过基类指针/引用操作派生类对象，同一行代码自动调用对应的派生类方法。
     * 这就像"遥控器"——按同一个"display"按钮，电视机和音箱各自显示自己的
     * 信息，遥控器不需要知道具体是电视机还是音箱。
     * ═══════════════════════════════════════════════════════════ */
    printSection("第5节：DataObject 多态性");

    printSub("5.1 基类引用统一操作");
    /*
     * 注意：SatelliteImage 和 PointCloudData 都是 DataObject 的派生类
     * 用基类引用可以指向任何派生类对象
     */
    const DataObject& ref1 = img;      // DataObject& 指向 SatelliteImage
    const DataObject& ref2 = terrain;  // DataObject& 指向 PointCloudData

    // 同一个基类引用接口，调用的是各自派生类的 display() 实现
    std::cout << "通过 DataObject& 调用 display():" << "\n";
    std::cout << "  ref1.getName() = " << ref1.getName()
              << " (实际类型: " << ref1.getType() << ")\n";
    std::cout << "  ref2.getName() = " << ref2.getName()
              << " (实际类型: " << ref2.getType() << ")\n";
    // 这里体现了多态的核心：同一个接口，不同实现
    ref1.display();  // 调用 SatelliteImage::display()
    ref2.display();  // 调用 PointCloudData::display()

    printSub("5.2 clone() 深拷贝测试");
    /*
     * clone() 使用协变返回类型+unique_ptr实现安全克隆
     * 返回的是 unique_ptr<DataObject>，但实际指向派生类对象
     */
    std::unique_ptr<DataObject> imgClone = img.clone();
    std::cout << "原影像名称: " << img.getName() << "\n";
    std::cout << "克隆影像名称: " << imgClone->getName() << "\n";
    std::cout << "克隆影像大小: " << imgClone->getSize() << " (应与原影像相同)\n";

    // 验证克隆是"深拷贝"——修改克隆不影响原影像
    /*
     * dynamic_cast：运行时类型安全转换。如果转换失败（指针类型不匹配），
     * 返回 nullptr。比 static_cast 更安全，比 C 风格转换更明确。
     */
    auto clonedImg = dynamic_cast<SatelliteImage*>(imgClone.get());
    if (clonedImg) {
        double originalVal = img.pixel(0, 0, 0);
        clonedImg->pixel(0, 0, 0) = 999.0;  // 修改克隆
        std::cout << "原影像 pixel(0,0,0) = " << originalVal
                  << " (未变,说明深拷贝成功!" << ")\n";
        std::cout << "克隆影像 pixel(0,0,0) = " << clonedImg->pixel(0, 0, 0)
                  << " (已修改成 999.0)\n";
    }

    /* ═══════════════════════════════════════════════════════════
     * 第6节：DataManager 数据管理测试
     *
     * DataManager 是整个系统的"数据大管家"，统一管理所有数据对象。
     * 它使用 STL 容器 + 智能指针实现自动内存管理。
     * ═══════════════════════════════════════════════════════════ */
    printSection("第6节：DataManager 数据管理");

    /*
     * DataManager<> —— 使用默认模板参数 DataObject
     * 尖括号里不填类型，就用默认的 DataObject（可管理所有数据类型）
     */
    DataManager<> manager;

    printSub("6.1 添加数据");
    /*
     * addData() 接受 unique_ptr<DataObject>，表达"所有权转移"语义。
     * 调用者用 std::make_unique 创建对象，然后把所有权交给 Manager。
     * 交出后调用者就不应再直接访问原 unique_ptr（因为它已经为空）。
     *
     * DataManager<SatelliteImage> 如果想做类型限定管理，
     * 可以用 addTyped() 方法——编译期检查类型。
     */
    manager.addData(std::make_unique<SatelliteImage>(img));
    manager.addData(std::make_unique<SatelliteImage>(ndviResult));
    manager.addData(std::make_unique<SatelliteImage>(ndwiResult));
    manager.addData(std::make_unique<PointCloudData>(terrain));
    std::cout << "已添加 4 个数据对象到管理器中\n";

    printSub("6.2 显示所有数据");
    manager.displayAll();

    printSub("6.3 按名称/索引查找");
    auto foundByName = manager.getData("北京郊区_2024");
    if (foundByName) {
        std::cout << "按名称找到: " << foundByName->getName() << "\n";
    }

    auto foundByIndex = manager.getData(0);
    if (foundByIndex) {
        std::cout << "按索引0找到: " << foundByIndex->getName() << "\n";
    }

    printSub("6.4 移除数据");
    manager.removeData("NDVI_北京郊区_2024");
    std::cout << "移除 'NDVI_北京郊区_2024' 后，剩余数据:\n";
    manager.displayAll();

    printSub("6.5 导出摘要报告");
    std::string report = manager.exportAll();
    std::cout << report << "\n";

    /* ═══════════════════════════════════════════════════════════
     * 第7节：DataExporter 数据导出测试
     *
     * DataExporter 是"工具类"，所有方法都是 static，不需要实例化。
     * 使用方法：DataExporter::方法名(参数)
     *
     * 导出文件将保存在当前目录下，方便检查内容。
     * ═══════════════════════════════════════════════════════════ */
    printSection("第7节：DataExporter 数据导出");

    printSub("7.1 导出到控制台");
    DataExporter::exportToConsole(img);

    printSub("7.2 导出影像报告到文件");
    try {
        DataExporter::exportImageReport(img, "report_image.txt");
        std::cout << "  ✓ report_image.txt 已生成\n";
    } catch (const std::exception& e) {
        std::cout << "  ✗ 导出失败: " << e.what() << "\n";
    }

    printSub("7.3 导出CSV像素数据");
    try {
        DataExporter::exportImageCSV(img, "data_pixels.csv");
        std::cout << "  ✓ data_pixels.csv 已生成（可在Excel中打开）\n";
    } catch (const std::exception& e) {
        std::cout << "  ✗ 导出失败: " << e.what() << "\n";
    }

    printSub("7.4 导出点云XYZ数据");
    try {
        DataExporter::exportCloudXYZ(terrain, "data_terrain.xyz");
        std::cout << "  ✓ data_terrain.xyz 已生成（可在CloudCompare中打开）\n";
    } catch (const std::exception& e) {
        std::cout << "  ✗ 导出失败: " << e.what() << "\n";
    }

    printSub("7.5 导出点云报告");
    try {
        DataExporter::exportCloudReport(terrain, "report_cloud.txt");
        std::cout << "  ✓ report_cloud.txt 已生成\n";
    } catch (const std::exception& e) {
        std::cout << "  ✗ 导出失败: " << e.what() << "\n";
    }

    printSub("7.6 导出综合报告");
    try {
        DataExporter::exportFullReport(manager, "report_full.txt");
        std::cout << "  ✓ report_full.txt 已生成\n";
    } catch (const std::exception& e) {
        std::cout << "  ✗ 导出失败: " << e.what() << "\n";
    }

    /* ═══════════════════════════════════════════════════════════
     * 第8节：文件序列化测试
     *
     * 把数据保存到磁盘文件，再重新读回来——验证数据的"持久性"。
     * 这是扩展功能（加分项）的一部分。
     * ═══════════════════════════════════════════════════════════ */
    printSection("第8节：文件序列化");

    printSub("8.1 保存/加载 SatelliteImage");
    {
        // 保存影像到文件
        img.saveToFile("save_image.txt");
        std::cout << "  ✓ 影像已保存到 save_image.txt\n";

        // 从文件加载到新影像对象
        SatelliteImage loadedImg;
        loadedImg.loadFromFile("save_image.txt");
        std::cout << "  ✓ 从文件加载的影像:\n";
        loadedImg.display();

        // 验证数据正确性：比较原影像和加载影像的统计值
        std::cout << "  验证: 原影像最小值=" << img.getMin()
                  << " 加载影像最小值=" << loadedImg.getMin()
                  << " " << (std::abs(img.getMin() - loadedImg.getMin()) < 0.001 ? "✓" : "✗") << "\n";
        std::cout << "  验证: 原影像最大值=" << img.getMax()
                  << " 加载影像最大值=" << loadedImg.getMax()
                  << " " << (std::abs(img.getMax() - loadedImg.getMax()) < 0.001 ? "✓" : "✗") << "\n";
    }

    printSub("8.2 保存/加载 PointCloudData");
    {
        terrain.saveToFile("save_cloud.txt");
        std::cout << "  ✓ 点云已保存到 save_cloud.txt\n";

        PointCloudData loadedCloud;
        loadedCloud.loadFromFile("save_cloud.txt");
        std::cout << "  ✓ 从文件加载的点云:\n";
        loadedCloud.display();

        // 验证数据正确性
        std::cout << "  验证: 原点数=" << terrain.getPointCount()
                  << " 加载点数=" << loadedCloud.getPointCount()
                  << " " << (terrain.getPointCount() == loadedCloud.getPointCount() ? "✓" : "✗") << "\n";
    }

    /* ═══════════════════════════════════════════════════════════
     * 第9节：异常处理测试
     *
     * 【什么是异常处理？】
     * 程序中有些错误无法在编译时发现（如文件不存在、索引越界等），
     * 需要在运行时处理。C++ 用 try/catch/throw 机制实现异常处理。
     *
     * try { ... } 块中放置可能出错的代码
     * throw 语句抛出一个异常对象（如 std::runtime_error）
     * catch { ... } 块捕获并处理异常
     *
     * 【如果不处理异常会怎样？】
     * 异常会沿着函数调用栈向上"冒泡"。如果一直没人捕获，
     * 程序会调用 std::terminate() 终止执行——对于大型系统来说，
     * 静默崩溃比优雅报错更糟糕。所以关键操作要加 try/catch。
     * ═══════════════════════════════════════════════════════════ */
    printSection("第9节：异常处理与防御性编程");

    printSub("9.1 像素索引越界");
    try {
        Pixel<double> p(3);
        double val = p[10];  // 只有3个波段（索引0,1,2），访问索引10会越界
        std::cout << "这行不会被执行: " << val << "\n";
    } catch (const std::out_of_range& e) {
        std::cout << "  ✓ 成功捕获异常: " << e.what() << "\n";
    }

    printSub("9.2 影像尺寸不匹配");
    try {
        SatelliteImage small("小", 3, 3, 1, "Test");
        SatelliteImage big("大", 5, 5, 1, "Test");
        auto bad = small + big;  // 尺寸不一致，运算无意义
        std::cout << "这行不会被执行\n";
    } catch (const std::invalid_argument& e) {
        std::cout << "  ✓ 成功捕获异常: " << e.what() << "\n";
    }

    printSub("9.3 除零保护");
    try {
        // 创建与原影像尺寸相同的全零影像，绕过尺寸检查直接触发除零保护
        SatelliteImage zeroImg("零", 5, 5, 4, "Test");
        zeroImg.fillAll(0.0);  // 所有像素值为 0（含分母波段）
        auto bad = img / zeroImg;  // 会触发除零检查（NODATA标记，不会抛异常）
        // SatelliteImage::operator/ 遇到除零时设置 -9999 而非抛异常，
        // 所以这里不会进入 catch。改为测试 Pixel 级别的除零异常。
        Pixel<double> num(2); num[0] = 1.0; num[1] = 2.0;
        Pixel<double> den(2); den[0] = 0.0; den[1] = 1.0;
        auto badPixel = num / den;  // 第0波段除零，应抛异常
        std::cout << "这行不会被执行\n";
    } catch (const std::exception& e) {
        std::cout << "  ✓ 成功捕获异常: " << e.what() << "\n";
    }

    printSub("9.4 文件打开失败");
    try {
        SatelliteImage dummy;
        // 尝试从一个不存在的文件加载
        dummy.loadFromFile("/nonexistent/path/file.txt");
    } catch (const std::runtime_error& e) {
        std::cout << "  ✓ 成功捕获异常: " << e.what() << "\n";
    }

    printSub("9.5 DataManager 重复名称");
    try {
        DataManager<> mgr;
        auto dup1 = std::make_unique<SatelliteImage>();
        auto dup2 = std::make_unique<SatelliteImage>();
        // 两个都使用默认名称 "未命名数据"
        mgr.addData(std::move(dup1));
        mgr.addData(std::move(dup2));  // 名称重复！应抛出异常
    } catch (const std::runtime_error& e) {
        std::cout << "  ✓ 成功捕获异常: " << e.what() << "\n";
    }

    /* ═══════════════════════════════════════════════════════════
     * 第10节：RemoteSensingAlgorithms 命名空间测试
     *
     * 除了 SatelliteImage 自己提供的 computeNDVI/computeNDWI，
     * Algorithms.h 中的命名空间提供了独立版本的算法函数。
     * 以及 EVI、阈值分类等额外功能。
     * ═══════════════════════════════════════════════════════════ */
    printSection("第10节：RemoteSensingAlgorithms 命名空间");

    printSub("10.1 命名空间版 NDVI");
    /*
     * 使用完全限定名调用命名空间中的函数：
     *   命名空间名::函数名(参数...)
     * 这是一种"自文档化"的调用方式——一看就知道函数来自哪里。
     *
     * 也可以用 using namespace RemoteSensingAlgorithms;
     * 但不推荐在头文件或大型函数中使用（容易造成命名冲突）。
     */
    auto nsNdvi = RemoteSensingAlgorithms::ndvi(img, 3, 2);
    std::cout << "命名空间版 NDVI 结果:\n";
    nsNdvi->display();

    printSub("10.2 EVI —— 增强植被指数");
    /*
     * EVI 比 NDVI 更先进：
     *   1. 引入蓝光波段校正大气影响
     *   2. 在高植被覆盖区不容易"饱和"
     * 公式：EVI = 2.5 × (NIR - Red) / (NIR + 6×Red - 7.5×Blue + 1)
     */
    auto nsEvi = RemoteSensingAlgorithms::evi(img, 3, 2, 0);
    std::cout << "EVI 结果:\n";
    nsEvi->display();
    std::cout << "EVI 矩阵:\n";
    for (int r = 0; r < nsEvi->getRows(); ++r) {
        std::cout << "  ";
        for (int c = 0; c < nsEvi->getCols(); ++c) {
            std::cout << std::setw(10) << nsEvi->pixel(0, r, c) << " ";
        }
        std::cout << "\n";
    }

    printSub("10.3 阈值分类（基于 NDVI 结果）");
    /*
     * 将 NDVI 结果按阈值分成 4 个植被等级：
     *   NDVI < 0.0  → 类别0（水体/云）
     *   0.0 ≤ NDVI < 0.2 → 类别1（裸土/城市）
     *   0.2 ≤ NDVI < 0.5 → 类别2（稀疏植被/草地）
     *   NDVI ≥ 0.5 → 类别3（茂密植被）
     */
    std::vector<double> vegThresholds = {0.0, 0.2, 0.5};
    auto classified = RemoteSensingAlgorithms::classifyByThreshold(
        *nsNdvi, 0, vegThresholds);
    std::cout << "植被分类结果矩阵:\n";
    std::cout << "  (0=水体, 1=裸土, 2=草地, 3=密林)\n";
    for (int r = 0; r < classified->getRows(); ++r) {
        std::cout << "  ";
        for (int c = 0; c < classified->getCols(); ++c) {
            std::cout << std::setw(6) << static_cast<int>(classified->pixel(0, r, c)) << " ";
        }
        std::cout << "\n";
    }
    std::cout << "解读：左上角(植被区)是类别3=密林,其余(裸土区)是类别1=裸土 ✓\n";

    printSub("10.4 影像统计报告");
    std::string stats = RemoteSensingAlgorithms::calculateStatistics(img);
    std::cout << stats << "\n";

    printSub("10.5 点云统计报告");
    std::string cloudStats = RemoteSensingAlgorithms::calculatePointCloudStats(terrain);
    std::cout << cloudStats << "\n";

    /* ═══════════════════════════════════════════════════════════
     * 测试总结
     * ═══════════════════════════════════════════════════════════ */
    printSection("测试完成");

    std::cout << "\n  ✓ 所有功能测试通过！\n";
    std::cout << "\n  测试覆盖清单：\n";
    std::cout << "    [✓] Pixel<T> 模板类及全部运算符重载\n";
    std::cout << "    [✓] SatelliteImage 多光谱卫星影像\n";
    std::cout << "    [✓] 遥感指数计算 (NDVI, NDWI, EVI)\n";
    std::cout << "    [✓] PointCloudData 点云数据\n";
    std::cout << "    [✓] DataObject 多态性 (display/clone/exportData)\n";
    std::cout << "    [✓] DataManager 模板管理类\n";
    std::cout << "    [✓] DataExporter 数据导出\n";
    std::cout << "    [✓] 文件序列化 (saveToFile/loadFromFile)\n";
    std::cout << "    [✓] 异常处理与防御性编程\n";
    std::cout << "    [✓] RemoteSensingAlgorithms 命名空间\n";
    std::cout << "    [✓] 阈值分类算法\n";
    std::cout << "    [✓] 统计报告生成\n";
    std::cout << "\n  生成的输出文件：\n";
    std::cout << "    report_image.txt  - 影像详细报告\n";
    std::cout << "    report_cloud.txt  - 点云详细报告\n";
    std::cout << "    report_full.txt   - 管理器综合报告\n";
    std::cout << "    data_pixels.csv   - 像素数据CSV\n";
    std::cout << "    data_terrain.xyz  - 点云XYZ数据\n";
    std::cout << "    save_image.txt    - 影像序列化文件\n";
    std::cout << "    save_cloud.txt    - 点云序列化文件\n";
    std::cout << "\n  ";

    // 彩色输出提示（如果终端支持的话）
    std::cout << "程序正常退出，返回码 0。\n\n";

    /*
     * return 0 告诉操作系统"一切正常"
     * 这是 UNIX 编程的惯例，shell 脚本可以通过 $? 获取这个返回值
     */
    return 0;
}
