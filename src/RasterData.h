/*
 * RasterData.h —— 栅格数据中间基类
 *
 * 【白话理解 —— 为什么需要一个"中间层"？】
 * 在遥感领域，"栅格数据"（Raster Data）是一个大类概念：所有以"行列网格"
 * 方式组织的数据都叫栅格数据。卫星影像是最常见的栅格数据，此外还有：
 *   - DEM（数字高程模型）
 *   - 地表温度产品
 *   - 分类结果图
 *   等等......
 *
 * 这些数据有一些共通的属性（行数、列数、波段数、空间分辨率等）和共通的
 * 操作（重采样、裁剪、波段提取等）。
 *
 * 如果把这些共通的东西直接写在 SatelliteImage 里，将来要增加 DEM 类
 * 就得重新写一遍——这就是代码重复（Code Duplication），维护时容易漏改。
 *
 * 通过引入 RasterData 中间层：
 *   DataObject           ← 最抽象的基类（所有数据类型的契约）
 *       ↑
 *   RasterData           ← 栅格数据的"公共仓库"（行/列/波段等共同属性）
 *       ↑
 *   SatelliteImage       ← 具体的卫星影像（多光谱、遥感指数等专有功能）
 *
 * 这就是"继承层次结构"的价值——把共通的东西往上提，减少重复。
 *
 * RasterData 仍然是抽象类——它实现了 DataObject 的部分要求，但把更具体
 * 的实现（如 clone、display 等）留给 SatelliteImage 去完成。
 */

#ifndef RASTERDATA_H
#define RASTERDATA_H

#include "DataObject.h"
#include "Pixel.h"
#include <vector>
#include <string>

class RasterData : public DataObject {
protected:
    /*
     * 栅格数据的"三维"结构
     *
     * 栅格影像可以用三个维度来描述：
     *   rows_    —— 行数（影像高度），比如 1000 行
     *   cols_    —— 列数（影像宽度），比如 1000 列
     *   bandCount_ —— 波段数（光谱维度），比如 Landsat8 有11个波段
     *
     * 所以一张多光谱影像的大小 = rows × cols × bandCount 个像素值
     */
    int rows_;
    int cols_;
    int bandCount_;

    /*
     * 空间分辨率（单位：米/像素）
     * 比如 Landsat8 全色波段分辨率约为 15m，多光谱波段约为 30m
     */
    double resolution_;

    /*
     * 地理坐标信息（简化为左上角坐标）
     * 在实际遥感应用中，还需要投影信息、旋转参数等。
     * 这里为了教学演示做了简化处理。
     */
    double originX_;  // 左上角 X 坐标（经度/投影坐标）
    double originY_;  // 左上角 Y 坐标（纬度/投影坐标）

public:
    /* ─────────────────────────────────────────────
     * 构造函数
     * ───────────────────────────────────────────── */

    /*
     * 默认构造函数
     * 创建一个"空"的栅格，相当于一张白纸
     */
    RasterData();

    /*
     * 完整参数构造函数
     *
     * 【参数传递设计原则】
     * int 类型直接传值（int 只有4字节，拷贝成本极低）
     * const std::string& 引用传递（string 可能很大，避免拷贝）
     * double 直接传值（8字节，拷贝成本可接受）
     */
    RasterData(const std::string& name,
               int rows, int cols, int bandCount,
               double resolution = 30.0,
               double originX = 0.0, double originY = 0.0);

    /*
     * 虚析构函数
     *
     * 虽然 RasterData 自己不分配什么特别的资源，但当通过
     * RasterData* 指针 delete SatelliteImage 对象时，
     * 虚析构函数保证正确的析构顺序（SatelliteImage → RasterData → DataObject）。
     *
     * 如果这里写成 ~RasterData() {}（非 virtual），编译器会因为
     * DataObject 已经声明了 virtual ~DataObject() 而自动把这里也当作 virtual。
     * 但显式写上 virtual 更清晰，让读代码的人一目了然。
     */
    virtual ~RasterData();

    /* ─────────────────────────────────────────────
     * 基本属性访问方法（getter）
     *
     * 【为什么用 inline 函数而不是直接让成员 public？】
     * 这涉及"封装"（Encapsulation）原则：
     *   如果 rows_ 是 public：任何人都可以写 obj.rows_ = -5;
     *                           ——数据可能被设成非法值
     *   如果 rows_ 是 private + getRows()：外部只能读取不能修改
     *                         如果需要修改，可以通过 setRows() 加验证逻辑
     * 封装让类对自己的数据有"绝对主权"，防止外部代码"乱来"。
     * ───────────────────────────────────────────── */
    int getRows()      const { return rows_; }
    int getCols()      const { return cols_; }
    int getBandCount() const { return bandCount_; }
    double getResolution() const { return resolution_; }
    double getOriginX()    const { return originX_; }
    double getOriginY()    const { return originY_; }

    /*
     * 属性设置方法（setter）
     * 可以在其中加入验证逻辑（如行列数不能为负数）
     */
    void setRows(int rows);
    void setCols(int cols);
    void setBandCount(int bandCount);
    void setResolution(double res);
    void setOrigin(double x, double y);

    /*
     * 从 DataObject 继承的 getSize() 有了一个合理的默认实现
     * 栅格数据的大小 = 行数 × 列数 × 波段数
     *
     * 但 RasterData 仍然不实现 display()、clone()、exportData()，
     * 所以它仍然是抽象类——具体的展示和导出逻辑留给 SatelliteImage。
     */
    size_t getSize() const override { return static_cast<size_t>(rows_ * cols_ * bandCount_); }
};

#endif  // RASTERDATA_H
