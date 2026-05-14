/*
 * RasterData.cpp —— 栅格数据中间基类的实现
 *
 * 【关于初始化列表中的基类构造】
 * 注意下面的构造函数：
 *   RasterData::RasterData()
 *       : DataObject()  ← 先调用父类（DataObject）的默认构造函数
 *       , rows_(0) ... ← 再初始化自己的成员
 *
 * C++ 的构造顺序是"从祖宗到孙子"：先构造 DataObject 部分，
 * 再构造 RasterData 部分，最后才进入函数体 {}。
 *
 * 如果在初始化列表中没有显式调用 DataObject 的构造函数，
 * 编译器会自动调用 DataObject 的默认构造函数（无参的那个）。
 *
 * 【析构顺序相反：从孙子到祖宗】
 * 先析构 RasterData 自己的成员，再析构 DataObject 的成员。
 * 这是 C++ 标准规定的，保证每个层级的清理都有序进行。
 */

#include "RasterData.h"

/*
 * 默认构造函数
 *
 * 设置合理的默认值：
 *   rows_ = 0, cols_ = 0, bandCount_ = 0  → 空栅格
 *   resolution_ = 30.0 → 默认 30 米分辨率（Landsat 多光谱典型值）
 *   originX_ = 0, originY_ = 0 → 原点在 (0, 0)
 *
 * 基类 DataObject 通过初始化列表中的 DataObject() 调用默认构造。
 */
RasterData::RasterData()
    : DataObject()  // 显式调用基类默认构造函数（不写也会自动调用，写了更清晰）
    , rows_(0)
    , cols_(0)
    , bandCount_(0)
    , resolution_(30.0)
    , originX_(0.0)
    , originY_(0.0)
{
    // 函数体：所有初始化已在初始化列表中完成，此处为空
    // 但可以在构造后做额外的操作（如日志输出等）
}

/*
 * 完整参数构造函数
 *
 * 参数说明：
 *   name       - 数据名称，传给 DataObject 的构造函数
 *   rows       - 行数
 *   cols       - 列数
 *   bandCount  - 波段数
 *   resolution - 空间分辨率（米/像素），默认 30m
 *   originX/Y  - 地理坐标原点
 *
 * 【DataObject(name, "Raster", rows*cols*bandCount) 详解】
 * 这里调用了 DataObject 的带参构造函数，设置了数据名称、类型和大小。
 * "Raster" 作为 type 传给基类，这样 DataObject::getType() 就能返回 "Raster"。
 * 大小初始化为像素总数（行×列×波段），这样 getSize() 基本实现就有了数据。
 */
RasterData::RasterData(const std::string& name,
                       int rows, int cols, int bandCount,
                       double resolution, double originX, double originY)
    : DataObject(name, "Raster", static_cast<size_t>(rows * cols * bandCount))
    , rows_(rows)
    , cols_(cols)
    , bandCount_(bandCount)
    , resolution_(resolution)
    , originX_(originX)
    , originY_(originY)
{
    /*
     * 【防御性编程 —— 参数验证】
     * 如果调用者传了非法参数（如负数行列），应该在构造时就发现问题，
     * 而不是等到后面计算时莫名其妙崩溃。
     *
     * 这里做基本的逻辑检查：行、列、波段数必须 > 0
     */
    if (rows <= 0 || cols <= 0 || bandCount <= 0) {
        throw std::invalid_argument(
            "RasterData 构造失败：行数、列数和波段数必须大于0！"
            " 传入值：rows=" + std::to_string(rows) +
            " cols=" + std::to_string(cols) +
            " bands=" + std::to_string(bandCount));
    }
}

/*
 * 虚析构函数
 * = default 让编译器生成默认析构体。
 * 虽然函数体是空的，但 virtual 关键字保证了正确的析构链。
 */
RasterData::~RasterData() = default;

/* ─────────────────────────────────────────────
 * Setter 方法实现
 *
 * 将 setter 放在 .cpp 中而非内联的原因是：
 *   1. 这些函数不需要频繁调用（不是性能瓶颈），不需要内联优化
 *   2. 放在 .cpp 减少头文件改动导致的重新编译
 *   3. 可以加入参数验证逻辑而不会让头文件变得臃肿
 * ───────────────────────────────────────────── */

void RasterData::setRows(int rows) {
    if (rows <= 0) {
        throw std::invalid_argument("行数必须大于0！传入值：" + std::to_string(rows));
    }
    rows_ = rows;
}

void RasterData::setCols(int cols) {
    if (cols <= 0) {
        throw std::invalid_argument("列数必须大于0！传入值：" + std::to_string(cols));
    }
    cols_ = cols;
}

void RasterData::setBandCount(int bandCount) {
    if (bandCount <= 0) {
        throw std::invalid_argument("波段数必须大于0！传入值：" + std::to_string(bandCount));
    }
    bandCount_ = bandCount;
}

void RasterData::setResolution(double res) {
    if (res <= 0.0) {
        throw std::invalid_argument("分辨率必须大于0！传入值：" + std::to_string(res));
    }
    resolution_ = res;
}

void RasterData::setOrigin(double x, double y) {
    originX_ = x;
    originY_ = y;
}
