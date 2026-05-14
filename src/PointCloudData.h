/*
 * PointCloudData.h —— LIDAR 点云数据类
 *
 * 【白话理解 —— 什么是点云？】
 * 如果卫星影像是一张"照片"，那点云就是一堆"三维坐标点"的集合。
 * 想象你在一个房间里，用激光测距仪每秒测量10万个点的三维位置（x, y, z），
 * 这些点就构成了一个"点云"——它描绘了房间的三维形状。
 *
 * 在遥感领域，LIDAR（Light Detection And Ranging，激光雷达）是最常见的
 * 点云数据来源。飞机或无人机搭载激光扫描仪飞过地面，采集数以百万计的三
 * 维点，精度可达厘米级。
 *
 * 点云数据的应用场景：
 *   - 地形测绘（DEM/DSM生成）
 *   - 建筑物三维建模
 *   - 森林冠层高度分析
 *   - 电力线检测
 *
 * 【类设计思路】
 *   DataObject → PointCloudData
 *   直接继承自 DataObject（中间没有类似 RasterData 的抽象层，
 *   因为点云和栅格数据差异太大，共通的中间层没有意义）
 *
 *   内部使用 std::vector<Point3D> 存储所有点
 *   每个 Point3D 包含：x, y, z, intensity（强度值）
 *
 * 【Point3D 结构体】
 * 结构体（struct）和类（class）在 C++ 中几乎一模一样，只有一个区别：
 *   struct 的成员默认是 public
 *   class  的成员默认是 private
 * 对 Point3D 这种纯数据容器，struct 更合适（所有字段公开，没有行为）。
 */

#ifndef POINTCLOUDDATA_H
#define POINTCLOUDDATA_H

#include "DataObject.h"
#include <vector>
#include <string>
#include <memory>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cmath>
#include <algorithm>

/*
 * Point3D —— 三维点结构体
 *
 * 【为什么用 struct 而不是 class？】
 * struct 默认 public 访问，适合"纯数据"类型。
 * x, y, z —— 空间坐标（单位通常是米）
 * intensity —— 激光反射强度值（0~255 或归一化值），反映地表材质
 *             植被反射强（高值），沥青路面反射弱（低值）
 */
struct Point3D {
    double x, y, z;
    double intensity;

    /*
     * 默认构造函数
     * 原点 (0, 0, 0)，强度为 0
     */
    Point3D() : x(0.0), y(0.0), z(0.0), intensity(0.0) {}

    /*
     * 完整参数构造函数
     * 【初始化列表 vs 函数体赋值】
     * 对于 double 这种基本类型，两者效率一样。
     * 但初始化列表是更好的习惯，因为它保证变量"出生"时就带有正确的值。
     */
    Point3D(double x_, double y_, double z_, double intens = 0.0)
        : x(x_), y(y_), z(z_), intensity(intens) {}

    /*
     * 计算两点之间的欧几里得距离
     * 公式：sqrt((x1-x2)^2 + (y1-y2)^2 + (z1-z2)^2)
     */
    double distanceTo(const Point3D& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        double dz = z - other.z;
        return std::sqrt(dx*dx + dy*dy + dz*dz);
    }
};

class PointCloudData : public DataObject {
private:
    /*
     * 点集合 —— 用 vector 存储所有三维点
     *
     * std::vector<Point3D> points_;
     * 这是一个"动态数组"，点云有多少个点，vector 就存储多少个 Point3D。
     *
     * 【内存估算】
     * 每个 Point3D 包含 4 个 double = 4 × 8 = 32 字节
     * 100万个点 → 约32MB（纯数据）+ vector 管理开销
     * 实际 LIDAR 点云动辄几千万甚至上亿点，需要格外注意内存管理
     */
    std::vector<Point3D> points_;

    /*
     * 点云的空间范围（包围盒/Bounding Box）
     * 用 min/max 六个值确定点云覆盖的空间区域
     */
    double minX_, maxX_;
    double minY_, maxY_;
    double minZ_, maxZ_;

    /*
     * 点云来源信息
     */
    std::string sensorType_;  // 传感器类型，如 "LIDAR", "Photogrammetry"
    double pointDensity_;     // 点密度（每平方米的点数）

    /*
     * 更新包围盒 —— 内部辅助函数
     * 遍历所有点，找出 x/y/z 的最小最大值
     * 放在 private 中，因为这个函数只给本类的其他方法调用
     */
    void updateBounds();

public:
    /* ─────────────────────────────────────────────
     * 构造函数
     * ───────────────────────────────────────────── */

    PointCloudData();
    PointCloudData(const std::string& name,
                   const std::string& sensorType = "LIDAR",
                   double density = 0.0);

    virtual ~PointCloudData() = default;

    /* ─────────────────────────────────────────────
     * DataObject 纯虚函数实现
     * ───────────────────────────────────────────── */

    void display() const override;

    std::unique_ptr<DataObject> clone() const override;

    std::string exportData() const override;

    size_t getSize() const override { return points_.size(); }

    /* ─────────────────────────────────────────────
     * 点操作
     * ───────────────────────────────────────────── */

    /*
     * 添加一个点
     */
    void addPoint(const Point3D& point);
    void addPoint(double x, double y, double z, double intensity = 0.0);

    /*
     * 批量添加点
     */
    void addPoints(const std::vector<Point3D>& points);

    /*
     * 获取点（只读访问）
     */
    const Point3D& getPoint(size_t index) const;
    size_t getPointCount() const { return points_.size(); }

    /*
     * 清空所有点
     */
    void clear() { points_.clear(); updateBounds(); }

    /*
     * 生成随机点云（用于测试）
     */
    void generateRandom(int numPoints,
                        double xRange = 100.0, double yRange = 100.0,
                        double zMin = 0.0, double zMax = 50.0);

    /* ─────────────────────────────────────────────
     * 统计方法
     * ───────────────────────────────────────────── */

    double getMeanZ() const;      // 平均高程
    double getStdDevZ() const;    // 高程标准差（反映地形起伏）
    double getMeanIntensity() const;  // 平均反射强度

    // 包围盒访问
    double getMinX() const { return minX_; }
    double getMaxX() const { return maxX_; }
    double getMinY() const { return minY_; }
    double getMaxY() const { return maxY_; }
    double getMinZ() const { return minZ_; }
    double getMaxZ() const { return maxZ_; }
    double getDensity() const { return pointDensity_; }

    /* ─────────────────────────────────────────────
     * 文件序列化
     * ───────────────────────────────────────────── */

    void saveToFile(const std::string& filename) const;
    void loadFromFile(const std::string& filename);
};

#endif  // POINTCLOUDDATA_H
