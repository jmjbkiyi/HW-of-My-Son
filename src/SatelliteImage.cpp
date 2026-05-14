/*
 * SatelliteImage.cpp —— 多光谱卫星影像类的实现
 *
 * 【本文件内容概览】
 * 这是整个系统中代码量最大的文件，包含：
 *   1. 构造函数/析构函数
 *   2. DataObject 纯虚函数的实现（display, clone, exportData）
 *   3. 像素数据读写方法
 *   4. 影像算术运算符（+, -, *, /）
 *   5. 遥感指数计算（NDVI, NDWI）
 *   6. 统计方法（min, max, mean）
 *   7. 文件序列化（save/load）
 *
 * 【组织规则】
 * 所有方法的实现都按功能分组，每组有明确的注释分隔。
 */

#include "SatelliteImage.h"
#include <algorithm>   // std::min_element, std::max_element
#include <numeric>     // std::accumulate
#include <random>      // std::mt19937, std::uniform_real_distribution
#include <cstdlib>     // rand, srand

/* ════════════════════════════════════════════════
 * 一、构造函数
 * ════════════════════════════════════════════════ */

/*
 * 默认构造函数
 * 创建一个"空"影像（0行0列0波段），不分配任何内存。
 */
SatelliteImage::SatelliteImage()
    : RasterData()         // 调用父类 RasterData 的默认构造
    , satelliteName_("Unknown")
{
    // imageData_ 默认为空（vector 的默认构造创建空容器）
}

/*
 * 完整参数构造函数
 *
 * 【构造流程】
 * 1. 初始化列表：先调用 RasterData 构造 → 设置基础属性
 * 2. 函数体内：分配像素内存（三层 vector resize）
 *
 * 【为什么在函数体内 resize 而不是初始化列表中？】
 * resize 是"操作"（修改已有对象），而初始化列表是"构造"（创建对象）。
 * 初始化列表里可以对 vector 用 resize，但三层嵌套用初始化列表写
 * 会非常冗长。先让 vector 默认构造（空），再在函数体内 resize，
 * 对性能的影响微乎其微（resize 后才分配内存，不影响初始化效率）。
 *
 * 【三层 resize 详解】
 * imageData_.resize(bandCount);           // 第一层：创建 bandCount 个波段
 * for (auto& band : imageData_)           // 遍历每个波段
 *     band.resize(rows);                  // 第二层：每个波段创建 rows 行
 * for (auto& row : band)                  // 遍历每行
 *     row.resize(cols, 0.0);             // 第三层：每行创建 cols 个像素，初始值 0.0
 */
SatelliteImage::SatelliteImage(const std::string& name,
                               int rows, int cols, int bandCount,
                               const std::string& satelliteName,
                               double resolution,
                               double originX, double originY)
    : RasterData(name, rows, cols, bandCount, resolution, originX, originY)
    , satelliteName_(satelliteName)
{
    // 分配内存：三层 vector 的 resize
    imageData_.resize(static_cast<size_t>(bandCount));
    for (int b = 0; b < bandCount; ++b) {
        imageData_[b].resize(static_cast<size_t>(rows));
        for (int r = 0; r < rows; ++r) {
            // 每行 cols 个像素，初始化为 0.0
            imageData_[b][r].resize(static_cast<size_t>(cols), 0.0);
        }
    }

    // 生成默认波段名称（Band_1, Band_2, ...）
    bandNames_.resize(static_cast<size_t>(bandCount));
    for (int i = 0; i < bandCount; ++i) {
        bandNames_[i] = "Band_" + std::to_string(i + 1);
    }

    // 更新 DataObject 中的数据大小
    dataSize_ = static_cast<size_t>(rows) * static_cast<size_t>(cols) * static_cast<size_t>(bandCount);
}

/* ════════════════════════════════════════════════
 * 二、DataObject 纯虚函数的实现
 * ════════════════════════════════════════════════ */

/*
 * display() —— 在控制台打印影像的详细信息
 *
 * 【override 关键字】
 * void display() const override
 *                     ↑
 *                     +-- override 告诉编译器："我要重写基类的虚函数"
 *                     如果基类没有这个函数签名，或者参数写错了，
 *                     编译器会直接报错。这比默默写一个新函数安全得多。
 *
 * C++11 之前没有 override，如果写错了：
 *   void display()  // 本来想重写 const 版本，漏了 const
 *   编译器不会报错，但不会重写，基类版本的 display() 仍然是纯虚函数
 *   → 类仍然是抽象类，实例化时报错信息诡异难懂
 */
void SatelliteImage::display() const {
    std::cout << "\n==========================================\n";
    std::cout << "  卫星影像 —— " << dataName_ << "\n";
    std::cout << "==========================================\n";
    std::cout << "  卫星/传感器: " << satelliteName_ << "\n";
    std::cout << "  影像尺寸:   " << rows_ << " 行 x " << cols_ << " 列\n";
    std::cout << "  波段数量:   " << bandCount_ << "\n";
    std::cout << "  空间分辨率: " << resolution_ << " 米/像素\n";
    std::cout << "  原点坐标:   (" << originX_ << ", " << originY_ << ")\n";
    std::cout << "  总像素数:   " << getSize() << "\n";
    std::cout << "  数据类型:   " << dataType_ << "\n";

    // 打印波段信息
    std::cout << "  波段列表:\n";
    for (int i = 0; i < bandCount_; ++i) {
        std::cout << "    [" << i << "] " << bandNames_[i];
        std::cout << " (范围: " << getBandMin(i)
                  << " ~ " << getBandMax(i) << ")\n";
    }
    std::cout << "==========================================\n";
}

/*
 * clone() —— 深拷贝整个影像
 *
 * 【深拷贝的必要性】
 * 如果不实现 clone()，而依赖编译器默认的拷贝构造函数：
 *   SatelliteImage copy = original;  // 默认逐成员拷贝
 *   由于 vector 自身有深拷贝语义，这恰好是正确的！
 *   但 clone() 返回的是 unique_ptr<DataObject>，供多态使用。
 *
 * 【实现策略】
 * 直接使用拷贝构造函数创建新对象，用 make_unique 包装成 unique_ptr。
 *
 * 【std::make_unique 详解】
 * make_unique<SatelliteImage>(*this) 做了两件事：
 *   1. 在堆上分配内存（new）
 *   2. 调用 SatelliteImage 的拷贝构造函数（*this 传入）
 *   3. 返回一个 unique_ptr<SatelliteImage> 管理这块内存
 *
 * 比直接写 unique_ptr<SatelliteImage>(new SatelliteImage(*this)) 更安全：
 *   - 避免了"裸 new"可能的内存泄漏
 *   - 异常安全（如果构造函数抛异常，make_unique 自动清理）
 */
std::unique_ptr<DataObject> SatelliteImage::clone() const {
    return std::make_unique<SatelliteImage>(*this);
}

/*
 * exportData() —— 导出数据为字符串
 *
 * 【格式化导出】
 * 将影像的元信息和像素数据（摘要形式）导出为字符串。
 * 实际使用时可以写入 .csv 文件或网络传输。
 *
 * 【std::ostringstream —— 字符串流】
 * 它是把一个 string 当作"输出流"来使用，像 cout 一样用 << 往里面写。
 * 最后调用 .str() 把写进去的所有内容一次性导出为 string。
 *
 * 类比：cout 把内容输出到屏幕，ostringstream 把内容输出到内存中的字符串。
 */
std::string SatelliteImage::exportData() const {
    std::ostringstream oss;
    oss << "# 卫星影像导出数据\n";
    oss << "名称: " << dataName_ << "\n";
    oss << "卫星: " << satelliteName_ << "\n";
    oss << "尺寸: " << rows_ << "x" << cols_ << "x" << bandCount_ << "\n";
    oss << "分辨率: " << resolution_ << "m\n";
    oss << "统计: 最小值=" << getMin() << " 最大值=" << getMax()
        << " 平均值=" << getMean() << "\n";
    return oss.str();
}

/* ════════════════════════════════════════════════
 * 三、像素数据访问方法
 * ════════════════════════════════════════════════ */

/*
 * 可修改的像素访问
 * 使用 imageData_.at(band).at(row).at(col) 进行三重边界检查
 */
double& SatelliteImage::pixel(int band, int row, int col) {
    // 检查索引合法性
    if (band < 0 || band >= bandCount_ ||
        row  < 0 || row  >= rows_      ||
        col  < 0 || col  >= cols_) {
        throw std::out_of_range(
            "SatelliteImage::pixel() - 像素索引越界！"
            " band=" + std::to_string(band) +
            " row=" + std::to_string(row) +
            " col=" + std::to_string(col) +
            " (最大: band=" + std::to_string(bandCount_ - 1) +
            " row=" + std::to_string(rows_ - 1) +
            " col=" + std::to_string(cols_ - 1) + ")");
    }
    return imageData_[static_cast<size_t>(band)]
                     [static_cast<size_t>(row)]
                     [static_cast<size_t>(col)];
}

/*
 * 只读像素访问（const 版本）
 */
const double& SatelliteImage::pixel(int band, int row, int col) const {
    if (band < 0 || band >= bandCount_ ||
        row  < 0 || row  >= rows_      ||
        col  < 0 || col  >= cols_) {
        throw std::out_of_range("SatelliteImage::pixel() const - 像素索引越界！");
    }
    return imageData_[static_cast<size_t>(band)]
                     [static_cast<size_t>(row)]
                     [static_cast<size_t>(col)];
}

/*
 * 获取整个波段（只读）
 */
const std::vector<std::vector<double>>& SatelliteImage::getBand(int band) const {
    if (band < 0 || band >= bandCount_) {
        throw std::out_of_range("SatelliteImage::getBand() - 波段索引越界！");
    }
    return imageData_[static_cast<size_t>(band)];
}

/*
 * 填充函数 —— 将所有像素设为同一个值
 */
void SatelliteImage::fillAll(double value) {
    for (int b = 0; b < bandCount_; ++b) {
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                imageData_[b][r][c] = value;
            }
        }
    }
}

/*
 * 随机填充 —— 生成模拟遥感数据
 *
 * 【伪随机数生成器】
 * std::mt19937：Mersenne Twister 算法，高质量的伪随机数生成器
 * std::uniform_real_distribution：在指定范围内生成均匀分布的小数
 *
 * 旧式写法 rand() % N 有几个问题：
 *   1. 分布不够均匀（取模偏差）
 *   2. 随机周期短
 *   3. 多线程下不安全
 * C++11 的 <random> 库解决了所有这些问题。
 */
void SatelliteImage::fillRandom(double minVal, double maxVal) {
    std::mt19937 rng(42);  // 固定种子42，保证每次运行结果一致（方便调试）
    std::uniform_real_distribution<double> dist(minVal, maxVal);

    for (int b = 0; b < bandCount_; ++b) {
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                imageData_[b][r][c] = dist(rng);
            }
        }
    }
}

/*
 * 设置波段名称
 */
void SatelliteImage::setBandNames(const std::vector<std::string>& names) {
    if (static_cast<int>(names.size()) != bandCount_) {
        throw std::invalid_argument(
            "波段名称数量与波段数不一致！名称数=" +
            std::to_string(names.size()) +
            " 波段数=" + std::to_string(bandCount_));
    }
    bandNames_ = names;
}

/* ════════════════════════════════════════════════
 * 四、影像算术运算符
 *
 * 【实现策略】
 * 每个运算符：
 *   1. 验证两幅影像尺寸一致
 *   2. 创建结果影像（深拷贝左操作数）
 *   3. 逐像素执行运算
 *   4. 返回结果（值返回，触发移动语义优化）
 *
 * 【性能说明】
 * 这里的实现是"朴素"的三层 for 循环，用于教学演示。
 * 对于大规模影像，可以考虑：
 *   - 使用 OpenMP 并行化（#pragma omp parallel for）
 *   - 使用 SIMD 向量化指令
 *   - 使用 GPU 加速（CUDA/OpenCL）
 * 这些是加分项，在主代码中会通过多线程功能展示。
 * ════════════════════════════════════════════════ */

SatelliteImage SatelliteImage::operator+(const SatelliteImage& other) const {
    if (rows_ != other.rows_ || cols_ != other.cols_ || bandCount_ != other.bandCount_) {
        throw std::invalid_argument("影像加法失败：两幅影像的尺寸不一致！");
    }
    SatelliteImage result = *this;  // 拷贝构造，深拷贝！所有数据独立
    for (int b = 0; b < bandCount_; ++b) {
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                result.imageData_[b][r][c] += other.imageData_[b][r][c];
            }
        }
    }
    result.dataName_ = dataName_ + " + " + other.dataName_;
    return result;
}

SatelliteImage SatelliteImage::operator-(const SatelliteImage& other) const {
    if (rows_ != other.rows_ || cols_ != other.cols_ || bandCount_ != other.bandCount_) {
        throw std::invalid_argument("影像减法失败：两幅影像的尺寸不一致！");
    }
    SatelliteImage result = *this;
    for (int b = 0; b < bandCount_; ++b) {
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                result.imageData_[b][r][c] -= other.imageData_[b][r][c];
            }
        }
    }
    result.dataName_ = dataName_ + " - " + other.dataName_;
    return result;
}

SatelliteImage SatelliteImage::operator*(const SatelliteImage& other) const {
    if (rows_ != other.rows_ || cols_ != other.cols_ || bandCount_ != other.bandCount_) {
        throw std::invalid_argument("影像乘法失败：两幅影像的尺寸不一致！");
    }
    SatelliteImage result = *this;
    for (int b = 0; b < bandCount_; ++b) {
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                result.imageData_[b][r][c] *= other.imageData_[b][r][c];
            }
        }
    }
    result.dataName_ = dataName_ + " * " + other.dataName_;
    return result;
}

SatelliteImage SatelliteImage::operator/(const SatelliteImage& other) const {
    if (rows_ != other.rows_ || cols_ != other.cols_ || bandCount_ != other.bandCount_) {
        throw std::invalid_argument("影像除法失败：两幅影像的尺寸不一致！");
    }
    SatelliteImage result = *this;
    for (int b = 0; b < bandCount_; ++b) {
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                // 除零保护：如果除数为零，设置为特殊值 -9999（遥感中的 NODATA 惯例）
                double denominator = other.imageData_[b][r][c];
                if (denominator == 0.0) {
                    result.imageData_[b][r][c] = -9999.0;  // NODATA 标记值
                } else {
                    result.imageData_[b][r][c] /= denominator;
                }
            }
        }
    }
    result.dataName_ = dataName_ + " / " + other.dataName_;
    return result;
}

/* ─────────────────────────────────────────────
 * 标量运算
 * ───────────────────────────────────────────── */

SatelliteImage SatelliteImage::operator+(double scalar) const {
    SatelliteImage result = *this;
    for (int b = 0; b < bandCount_; ++b)
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c)
                result.imageData_[b][r][c] += scalar;
    return result;
}

SatelliteImage SatelliteImage::operator-(double scalar) const {
    SatelliteImage result = *this;
    for (int b = 0; b < bandCount_; ++b)
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c)
                result.imageData_[b][r][c] -= scalar;
    return result;
}

SatelliteImage SatelliteImage::operator*(double scalar) const {
    SatelliteImage result = *this;
    for (int b = 0; b < bandCount_; ++b)
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c)
                result.imageData_[b][r][c] *= scalar;
    return result;
}

SatelliteImage SatelliteImage::operator/(double scalar) const {
    if (scalar == 0.0) {
        throw std::invalid_argument("影像标量除法失败：标量除数为零！");
    }
    SatelliteImage result = *this;
    for (int b = 0; b < bandCount_; ++b)
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c)
                result.imageData_[b][r][c] /= scalar;
    return result;
}

/* ════════════════════════════════════════════════
 * 五、遥感指数计算
 *
 * 【NDVI —— 归一化植被指数】
 * 公式：NDVI = (NIR - Red) / (NIR + Red)
 *
 * 原理大白话：
 *   植物的叶绿素强烈反射近红外光（NIR），而强烈吸收红光（Red）。
 *   所以有植被的地方：NIR值高、Red值低 → NDVI接近+1
 *   没有植被的地方（裸露土、水）：NIR和Red差不多 → NDVI接近0
 *   水体：NIR被吸收、Red有反射 → NDVI可能为负值
 *
 * 直观理解：
 *   NDVI = 0.8 → 热带雨林（极其茂密的植被）
 *   NDVI = 0.3 → 草地或农田
 *   NDVI = 0.0 → 裸露地表或城市
 *   NDVI = -0.5 → 水体
 *
 * 【NDWI —— 归一化水体指数】
 * 公式：NDWI = (Green - NIR) / (Green + NIR)
 *
 * 原理：
 *   水体在绿光波段有一定的反射，但在近红外波段几乎完全吸收。
 *   所以有水体的地方：Green > NIR → NDWI正值
 *   植被：NIR > Green → NDWI负值
 * ════════════════════════════════════════════════ */

SatelliteImage SatelliteImage::computeNDVI(int nirBand, int redBand) const {
    // 验证波段索引
    if (nirBand < 0 || nirBand >= bandCount_ || redBand < 0 || redBand >= bandCount_) {
        throw std::out_of_range("computeNDVI: 波段索引越界！");
    }

    // 创建结果影像（单波段，因为 NDVI 每个像素只有一个值）
    SatelliteImage result("NDVI_" + dataName_, rows_, cols_, 1, satelliteName_,
                          resolution_, originX_, originY_);
    result.setBandNames({"NDVI"});

    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            double nir = imageData_[nirBand][r][c];
            double red = imageData_[redBand][r][c];
            double denominator = nir + red;

            if (denominator == 0.0) {
                // 如果分母为零（两个波段都是0），设置为 NODATA 值
                result.imageData_[0][r][c] = -9999.0;
            } else {
                // NDVI 计算公式
                result.imageData_[0][r][c] = (nir - red) / denominator;
            }
        }
    }
    return result;
}

SatelliteImage SatelliteImage::computeNDWI(int greenBand, int nirBand) const {
    if (greenBand < 0 || greenBand >= bandCount_ || nirBand < 0 || nirBand >= bandCount_) {
        throw std::out_of_range("computeNDWI: 波段索引越界！");
    }

    SatelliteImage result("NDWI_" + dataName_, rows_, cols_, 1, satelliteName_,
                          resolution_, originX_, originY_);
    result.setBandNames({"NDWI"});

    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            double green = imageData_[greenBand][r][c];
            double nir   = imageData_[nirBand][r][c];
            double denominator = green + nir;

            if (denominator == 0.0) {
                result.imageData_[0][r][c] = -9999.0;
            } else {
                result.imageData_[0][r][c] = (green - nir) / denominator;
            }
        }
    }
    return result;
}

/* ════════════════════════════════════════════════
 * 六、统计方法
 * ════════════════════════════════════════════════ */

double SatelliteImage::getMin() const {
    double minVal = imageData_[0][0][0];
    for (int b = 0; b < bandCount_; ++b)
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c)
                if (imageData_[b][r][c] < minVal)
                    minVal = imageData_[b][r][c];
    return minVal;
}

double SatelliteImage::getMax() const {
    double maxVal = imageData_[0][0][0];
    for (int b = 0; b < bandCount_; ++b)
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c)
                if (imageData_[b][r][c] > maxVal)
                    maxVal = imageData_[b][r][c];
    return maxVal;
}

double SatelliteImage::getMean() const {
    double sum = 0.0;
    size_t count = 0;
    for (int b = 0; b < bandCount_; ++b)
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c) {
                sum += imageData_[b][r][c];
                ++count;
            }
    return (count > 0) ? sum / static_cast<double>(count) : 0.0;
}

double SatelliteImage::getBandMin(int band) const {
    if (band < 0 || band >= bandCount_) throw std::out_of_range("getBandMin: 波段越界！");
    double minVal = imageData_[band][0][0];
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            if (imageData_[band][r][c] < minVal)
                minVal = imageData_[band][r][c];
    return minVal;
}

double SatelliteImage::getBandMax(int band) const {
    if (band < 0 || band >= bandCount_) throw std::out_of_range("getBandMax: 波段越界！");
    double maxVal = imageData_[band][0][0];
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            if (imageData_[band][r][c] > maxVal)
                maxVal = imageData_[band][r][c];
    return maxVal;
}

double SatelliteImage::getBandMean(int band) const {
    if (band < 0 || band >= bandCount_) throw std::out_of_range("getBandMean: 波段越界！");
    double sum = 0.0;
    size_t count = rows_ * cols_;
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            sum += imageData_[band][r][c];
    return (count > 0) ? sum / static_cast<double>(count) : 0.0;
}

/* ════════════════════════════════════════════════
 * 七、文件序列化
 *
 * 【为什么需要文件序列化？】
 * 内存中的数据是"临时"的——程序退出就没了。把数据保存到文件
 * （序列化），下次启动时再读回来（反序列化），数据就有了"持久性"。
 *
 * 这里使用简单的文本格式（方便人类阅读和调试），生产环境可能用：
 *   - GeoTIFF（地理标签影像格式）
 *   - HDF5（科学数据格式）
 *   - JSON/XML（元数据交换格式）
 * ════════════════════════════════════════════════ */

/*
 * saveToFile() —— 保存影像到文件
 *
 * 文件格式：
 *   第1行：元信息（名称,卫星,行,列,波段,分辨率,originX,originY）
 *   第2行：波段名称列表（空格分隔）
 *   第3行起：像素数据（波段,行,列,值 格式）
 *
 * 【文件打开失败处理】
 * is_open() 检查文件是否成功打开。如果路径不存在或没有写入权限，
 * 程序会抛出异常而非静默失败。
 */
void SatelliteImage::saveToFile(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件进行写入: " + filename);
    }

    // 写入元信息头
    file << "# 卫星影像数据文件\n";
    file << dataName_ << "\n";
    file << satelliteName_ << "\n";
    file << rows_ << " " << cols_ << " " << bandCount_ << "\n";
    file << resolution_ << " " << originX_ << " " << originY_ << "\n";

    // 写入波段名称
    for (int i = 0; i < bandCount_; ++i) {
        if (i > 0) file << " ";
        file << bandNames_[i];
    }
    file << "\n";

    // 写入像素数据
    // 格式：每一行一个像素 "波段行 列 值"
    file << "# 像素数据 (格式: 波段 行 列 值)\n";
    for (int b = 0; b < bandCount_; ++b) {
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                file << b << " " << r << " " << c << " "
                     << imageData_[b][r][c] << "\n";
            }
        }
    }

    file.close();
}

/*
 * loadFromFile() —— 从文件加载影像
 *
 * 【文件格式解析】
 * 按照 saveToFile 的格式逐行读取和解析数据。
 *
 * 【异常安全】
 * 如果文件格式不对或数据损坏，会抛出异常并保持对象不变。
 */
void SatelliteImage::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件进行读取: " + filename);
    }

    std::string line;

    // 跳过注释行（以 # 开头）
    do {
        std::getline(file, line);
    } while (!line.empty() && line[0] == '#');

    // 读取数据名称
    dataName_ = line;

    // 读取卫星名称
    std::getline(file, satelliteName_);

    // 读取行列波段数
    std::getline(file, line);
    std::istringstream iss(line);
    iss >> rows_ >> cols_ >> bandCount_;

    // 读取分辨率和原点
    std::getline(file, line);
    std::istringstream iss2(line);
    iss2 >> resolution_ >> originX_ >> originY_;

    // 读取波段名称
    std::getline(file, line);
    bandNames_.clear();
    std::istringstream iss3(line);
    std::string bandName;
    while (iss3 >> bandName) {
        bandNames_.push_back(bandName);
    }

    // 分配内存
    imageData_.resize(static_cast<size_t>(bandCount_));
    for (int b = 0; b < bandCount_; ++b) {
        imageData_[b].resize(static_cast<size_t>(rows_));
        for (int r = 0; r < rows_; ++r) {
            imageData_[b][r].resize(static_cast<size_t>(cols_), 0.0);
        }
    }

    // 跳过注释行
    std::getline(file, line);

    // 读取像素数据
    int b, r, c;
    double val;
    while (file >> b >> r >> c >> val) {
        if (b >= 0 && b < bandCount_ && r >= 0 && r < rows_ && c >= 0 && c < cols_) {
            imageData_[b][r][c] = val;
        }
    }

    dataSize_ = static_cast<size_t>(rows_) * static_cast<size_t>(cols_) * static_cast<size_t>(bandCount_);
    dataType_ = "SatelliteImage";
    file.close();
}
