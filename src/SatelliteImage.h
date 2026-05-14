/*
 * SatelliteImage.h —— 多光谱卫星影像类
 *
 * 【白话理解 —— 这是系统的"主角"】
 * SatelliteImage 代表一张完整的卫星遥感影像。它是整个系统最核心、
 * 最复杂的数据类型。一张卫星影像本质上是一个"三维数据立方体"：
 *
 *   - 第1维（行/Row）：影像的高度方向
 *   - 第2维（列/Col）：影像的宽度方向
 *   - 第3维（波段/Band）：光谱维度（红/绿/蓝/近红外 等）
 *
 * 可以把一张多光谱影像想象成"一摞扑克牌"：
 *   - 每张牌面是一个波段（比如红光波段）
 *   - 牌面上的每个像素位置有一个数值
 *   - 摞在一起就组成了"数据立方体"
 *
 * 【继承关系】
 *   DataObject → RasterData → SatelliteImage
 *
 * SatelliteImage 从 RasterData 继承了行列/波段/分辨率等属性，
 * 从 DataObject 继承了名称/类型/大小等属性以及纯虚函数接口。
 *
 * 【需要实现的纯虚函数（来自 DataObject 的"强制任务"）】
 *   - display()    : 在屏幕上展示影像的基本信息
 *   - clone()      : 深拷贝一份完整的影像（包括所有像素数据）
 *   - exportData() : 将影像数据导出为字符串格式
 *   - getSize()    : 已在 RasterData 中实现（rows×cols×bands），这里继承即可
 */

#ifndef SATELLITEIMAGE_H
#define SATELLITEIMAGE_H

#include "RasterData.h"
#include "Pixel.h"
#include <vector>
#include <string>
#include <memory>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cmath>

/*
 * SatelliteImage 类
 *
 * 【public 继承】
 * class SatelliteImage : public RasterData { ... };
 *   - 这是"公有继承"（Public Inheritance），表达 is-a 关系：
 *     "卫星影像 is-a 栅格数据"（反过来不成立）
 *   - 基类的 public 成员在派生类中仍是 public
 *   - 基类的 protected 成员在派生类中仍是 protected
 *   - 基类的 private 成员在任何地方都不可直接访问（包括派生类）
 */
class SatelliteImage : public RasterData {
private:
    /*
     * 【核心数据存储 —— 三维嵌套 vector】
     *
     * std::vector<std::vector<std::vector<double>>> imageData_;
     *
     * 这看起来有点吓人，拆开来看：
     *   imageData_ 是一个 vector（最外层 → 波段）
     *   它的每个元素是一个 vector（中间层 → 行）
     *   每个元素的每个元素又是一个 vector（最内层 → 列/像素值）
     *
     * 所以访问方式为：imageData_[band][row][col] → double 像素值
     *
     * 【为什么用 double 而不是 Pixel<T> 做元素？】
     * Pixel<T> 是"单个像素的容器"，适合表达一个像素的多个波段。
     * 而在这里，波段被提升到了最外层，每个波段是一个二维平面（行×列）。
     * 这种"波段优先"（Band-Interleaved）的存储方式在遥感中很常见，
     * 被称为 BSQ 格式（Band Sequential）。
     *
     * 如果要表达某个像素(b,r,c)的所有波段值，需要遍历 imageData_[0..B][r][c]。
     *
     * 【内存使用警告】
     * 三层嵌套 vector 会产生一定的内存开销（每层 vec 有自己的管理数据）。
     * 对于 1000×1000×4 波段的影像（400万个像素值），内存占用约：
     *   400万 × 8字节(double) = 32MB（纯数据）
     *   + vector 管理开销 ≈ 几百 KB
     * 总内存占用在可接受范围内。
     *
     * 对于更大的影像（如 10000×10000），建议使用"一维数组模拟三维"的方式
     * 来减少 vector 嵌套开销，但这里为了教学清晰性使用三层嵌套。
     */
    std::vector<std::vector<std::vector<double>>> imageData_;

    /*
     * 卫星/传感器名称（如 "Landsat-8"、"Sentinel-2"）
     */
    std::string satelliteName_;

    /*
     * 波段名称列表（如 {"Coastal", "Blue", "Green", "Red", "NIR", ...}）
     */
    std::vector<std::string> bandNames_;

public:
    /* ─────────────────────────────────────────────
     * 构造函数
     * ───────────────────────────────────────────── */

    /*
     * 默认构造函数 —— 创建空影像
     */
    SatelliteImage();

    /*
     * 完整参数构造函数
     *
     * 参数说明：
     *   name          - 数据名称
     *   rows, cols    - 影像行列数
     *   bandCount     - 波段数
     *   satelliteName - 卫星/传感器名称
     *   resolution    - 空间分辨率（米/像素）
     *   originX, originY - 地理原点坐标
     *
     * 构造时自动分配所有像素内存，所有像素初始化为 0.0。
     */
    SatelliteImage(const std::string& name,
                   int rows, int cols, int bandCount,
                   const std::string& satelliteName = "Unknown",
                   double resolution = 30.0,
                   double originX = 0.0, double originY = 0.0);

    /*
     * 析构函数
     * 使用 = default，因为 vector 会自动释放自己的内存。
     * 但必须是 virtual（从 DataObject 虚继承链继承而来）。
     */
    virtual ~SatelliteImage() = default;

    /* ─────────────────────────────────────────────
     * 纯虚函数实现 —— 履行 DataObject 的"契约"
     * ───────────────────────────────────────────── */

    void display() const override;

    /*
     * clone() —— 深拷贝整个影像
     *
     * 【深拷贝的完整实现】
     * 这里不能简单地用 = default（编译器默认只会逐成员拷贝，虽然
     * vector 的拷贝构造能做到深拷贝，但返回类型是 unique_ptr<DataObject>，
     * 需要额外包装）。
     *
     * 返回 unique_ptr<DataObject>，通过多态让调用者以基类指针使用。
     *
     * 【unique_ptr 的移动语义】
     * 函数内创建 unique_ptr<SatelliteImage>，返回时自动"移动"（move）
     * 转换为 unique_ptr<DataObject>。移动语义不拷贝数据，只转移所有权。
     * unique_ptr 不能被拷贝（= 独占所有权），只能被移动。
     */
    std::unique_ptr<DataObject> clone() const override;

    std::string exportData() const override;
    // getSize() 从 RasterData 继承，不需要重写

    /* ─────────────────────────────────────────────
     * 像素数据访问方法
     * ───────────────────────────────────────────── */

    /*
     * 获取某个波段、某行、某列的像素值
     *
     * 【三层 at() 嵌套】
     * imageData_.at(band).at(row).at(col)
     *   at() 和 [] 的区别：at() 会检查越界，[] 不会。
     *   对于遥感影像这种大规模数据，越界访问是常见 bug，
     *   用 at() 可以在出问题第一时间抛出异常，帮助调试。
     *
     * 【返回引用 vs 返回值】
     * double& 返回引用 → 可以直接赋值修改像素值：
     *   img.pixel(0, 10, 20) = 0.5;  // ✓ 修改了波段0、第10行、第20列的像素
     * 如果返回 double（值），则上面的赋值只会修改临时拷贝。
     */
    double& pixel(int band, int row, int col);
    const double& pixel(int band, int row, int col) const;

    /*
     * 获取某个波段的完整二维数据（只读）
     */
    const std::vector<std::vector<double>>& getBand(int band) const;

    /*
     * 设置所有像素值为同一个值（初始化用）
     */
    void fillAll(double value);

    /*
     * 用随机值填充影像（用于生成测试数据）
     * 值域范围 [minVal, maxVal)
     */
    void fillRandom(double minVal = 0.0, double maxVal = 1.0);

    /*
     * 设置/获取波段名称
     */
    void setBandNames(const std::vector<std::string>& names);
    const std::vector<std::string>& getBandNames() const { return bandNames_; }

    /* ─────────────────────────────────────────────
     * 影像运算 —— 整个影像级别的算术操作
     *
     * 这些方法支持两个影像的逐像素运算，或者影像与标量的运算。
     * 所有运算都创建新影像（不修改原影像）。
     * ───────────────────────────────────────────── */

    /*
     * 两幅影像的逐像素加法
     * 要求两幅影像的行列数和波段数完全一致
     */
    SatelliteImage operator+(const SatelliteImage& other) const;

    /*
     * 两幅影像的逐像素减法
     */
    SatelliteImage operator-(const SatelliteImage& other) const;

    /*
     * 两幅影像的逐像素乘法
     */
    SatelliteImage operator*(const SatelliteImage& other) const;

    /*
     * 两幅影像的逐像素除法（带除零保护）
     */
    SatelliteImage operator/(const SatelliteImage& other) const;

    /*
     * 影像与标量的运算
     */
    SatelliteImage operator+(double scalar) const;
    SatelliteImage operator-(double scalar) const;
    SatelliteImage operator*(double scalar) const;
    SatelliteImage operator/(double scalar) const;

    /* ─────────────────────────────────────────────
     * 遥感指数计算
     *
     * 这些是遥感领域的核心算法。遥感指数是对不同波段的像素值进行
     * 数学运算（通常是比值运算），用来突出某种地表特征。
     *
     * 最经典的两个指数：
     *   NDVI (归一化植被指数): (NIR - Red) / (NIR + Red)
     *     → 值域 [-1, 1]，正值越大表示植被越茂密
     *   NDWI (归一化水体指数): (Green - NIR) / (Green + NIR)
     *     → 值域 [-1, 1]，正值越大表示水体越多
     * ───────────────────────────────────────────── */

    /*
     * 计算 NDVI
     * nirBand: 近红外波段索引
     * redBand: 红光波段索引
     * 返回一个新的单波段影像，每个像素是 NDVI 值
     */
    SatelliteImage computeNDVI(int nirBand, int redBand) const;

    /*
     * 计算 NDWI
     * greenBand: 绿光波段索引
     * nirBand: 近红外波段索引
     */
    SatelliteImage computeNDWI(int greenBand, int nirBand) const;

    /* ─────────────────────────────────────────────
     * 统计方法
     * ───────────────────────────────────────────── */

    /*
     * 计算整个影像（所有波段）的最小值、最大值和平均值
     */
    double getMin()  const;
    double getMax()  const;
    double getMean() const;

    /*
     * 计算指定波段的统计信息
     */
    double getBandMin(int band)  const;
    double getBandMax(int band)  const;
    double getBandMean(int band) const;

    /* ─────────────────────────────────────────────
     * 文件序列化 —— 扩展功能
     * ───────────────────────────────────────────── */

    /*
     * 保存影像到文本文件
     * 格式：第一行是元信息，后续行是像素数据
     *
     * 【文件操作基础】
     * std::ofstream：output file stream 的缩写，用于写文件
     * 文件打开失败（如路径不存在）用 is_open() 检查
     */
    void saveToFile(const std::string& filename) const;

    /*
     * 从文本文件加载影像
     * 需要文件格式和 saveToFile 一致
     */
    void loadFromFile(const std::string& filename);

    // 获取卫星名称
    const std::string& getSatelliteName() const { return satelliteName_; }
};

#endif  // SATELLITEIMAGE_H
