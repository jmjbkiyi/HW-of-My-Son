/*
 * Algorithms.h —— 遥感算法命名空间
 *
 * 【白话理解 —— 什么是命名空间（namespace）？】
 * 命名空间就像是给代码加了"姓氏"。比如：
 *   std::vector   → STL库的vector
 *   cv::Mat       → OpenCV的Mat
 *   Algorithms::ndvi() → 我们写的NDVI函数
 *
 * 为什么需要命名空间？
 *   假设你和同事都写了一个叫 calculate() 的函数，链接时就会冲突。
 *   加上命名空间后：teaA::calculate() 和 teaB::calculate() 互不冲突。
 *
 * 命名空间可以嵌套、可以分文件、可以 using（但不推荐在头文件中 using）。
 *
 * 【为什么把算法放在命名空间而不是类中？】
 * 算法函数是"无状态"的——它们接收输入、返回输出，不保存自己的数据。
 * 这种"纯函数"放在命名空间中比放在类中更自然：
 *   - 不需要先创建对象再调用 → 直接 Algorithms::ndvi(img, 3, 2)
 *   - 没有类实例的 overhead
 *   - 更容易扩展（添加新算法只需加函数，不涉及类结构）
 *
 * 【本命名空间包含的算法】
 *   ndvi()  —— 归一化植被指数 (Normalized Difference Vegetation Index)
 *   ndwi()  —— 归一化水体指数 (Normalized Difference Water Index)
 *   evi()   —— 增强植被指数 (Enhanced Vegetation Index)
 *   savi()  —— 土壤调节植被指数 (Soil-Adjusted Vegetation Index)
 *   calculateStatistics()  —— 计算影像统计信息
 *   classifyByThreshold()  —— 简单阈值分类
 */

#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "SatelliteImage.h"
#include "PointCloudData.h"
#include <memory>
#include <string>
#include <vector>
#include <cmath>
#include <stdexcept>

/*
 * 命名空间 RemoteSensingAlgorithms
 *
 * 【语法】
 * namespace RemoteSensingAlgorithms {
 *     // 所有声明和定义都在大括号内
 * }
 *
 * 使用时：RemoteSensingAlgorithms::ndvi(img, nirBand, redBand)
 * 或者：using namespace RemoteSensingAlgorithms;  // 不推荐在头文件中使用
 */
namespace RemoteSensingAlgorithms {

/*
 * NDVI —— 归一化植被指数
 *
 * 【公式】：NDVI = (NIR - RED) / (NIR + RED)
 * 【值域】：[-1, 1]
 * 【解读】：
 *   0.6 ~ 1.0  → 茂密植被（雨林、健康农田）
 *   0.2 ~ 0.5  → 稀疏植被（草地、灌木）
 *   -0.1 ~ 0.2 → 裸露地表、城市
 *   -1.0 ~ -0.1 → 水体、雪、云
 *
 * 【为什么比值能反映植被？】
 * 植物叶绿素在近红外波段（NIR, ~0.8μm）像镜子一样反射，
 * 在红光波段（Red, ~0.65μm）像海绵一样吸收。
 * (NIR-RED)越大说明反射差异越大 → 植被越茂密
 * 除以(NIR+RED)是为了做"归一化"——消除光照强度和地形阴影的影响。
 *
 * 【参数】
 *   image   - 输入的多光谱影像
 *   nirBand - 近红外波段的索引（如 Landsat8 的波段5）
 *   redBand - 红光波段的索引（如 Landsat8 的波段4）
 *
 * 【返回值】
 *   unique_ptr<SatelliteImage> - 单波段的 NDVI 结果影像
 *   使用智能指针返回，避免返回值拷贝的巨大开销（移动语义）
 */
inline std::unique_ptr<SatelliteImage> ndvi(const SatelliteImage& image,
                                             int nirBand, int redBand) {
    // 波段索引验证
    if (nirBand < 0 || nirBand >= image.getBandCount() ||
        redBand < 0 || redBand >= image.getBandCount()) {
        throw std::out_of_range("Algorithms::ndvi() - 波段索引越界！");
    }

    auto result = std::make_unique<SatelliteImage>(
        "NDVI_" + image.getName(),
        image.getRows(), image.getCols(), 1,
        image.getSatelliteName(),
        image.getResolution(),
        image.getOriginX(), image.getOriginY()
    );
    result->setBandNames({"NDVI"});

    for (int r = 0; r < image.getRows(); ++r) {
        for (int c = 0; c < image.getCols(); ++c) {
            double nir = image.pixel(nirBand, r, c);
            double red = image.pixel(redBand, r, c);
            double denom = nir + red;
            if (denom == 0.0) {
                result->pixel(0, r, c) = -9999.0;
            } else {
                result->pixel(0, r, c) = (nir - red) / denom;
            }
        }
    }
    return result;
}

/*
 * NDWI —— 归一化水体指数
 *
 * 【公式】：NDWI = (GREEN - NIR) / (GREEN + NIR)
 * 【值域】：[-1, 1]
 * 【解读】：
 *   正值（>0）→ 水体
 *   负值（<0）→ 植被、裸地、建筑
 *
 * 【原理】
 * 水体在绿光波段有一定反射（所以水看起来是绿的），
 * 但在近红外波段几乎完全吸收（NIR 值接近 0）。
 * 因此 (GREEN - NIR) 对水体为正值。
 * 植物则相反：NIR 反射强、GREEN 反射弱 → (GREEN - NIR) 为负。
 */
inline std::unique_ptr<SatelliteImage> ndwi(const SatelliteImage& image,
                                              int greenBand, int nirBand) {
    if (greenBand < 0 || greenBand >= image.getBandCount() ||
        nirBand   < 0 || nirBand   >= image.getBandCount()) {
        throw std::out_of_range("Algorithms::ndwi() - 波段索引越界！");
    }

    auto result = std::make_unique<SatelliteImage>(
        "NDWI_" + image.getName(),
        image.getRows(), image.getCols(), 1,
        image.getSatelliteName(),
        image.getResolution(),
        image.getOriginX(), image.getOriginY()
    );
    result->setBandNames({"NDWI"});

    for (int r = 0; r < image.getRows(); ++r) {
        for (int c = 0; c < image.getCols(); ++c) {
            double green = image.pixel(greenBand, r, c);
            double nir   = image.pixel(nirBand, r, c);
            double denom = green + nir;
            if (denom == 0.0) {
                result->pixel(0, r, c) = -9999.0;
            } else {
                result->pixel(0, r, c) = (green - nir) / denom;
            }
        }
    }
    return result;
}

/*
 * EVI —— 增强植被指数
 *
 * 【公式】：EVI = 2.5 × (NIR - RED) / (NIR + 6×RED - 7.5×BLUE + 1)
 *
 * 【为什么需要 EVI 而不仅仅是 NDVI？】
 * NDVI 有两个缺点：
 *   1. 在高植被覆盖区容易"饱和"（植被很茂密时 NDVI 不再增长）
 *   2. 受大气气溶胶影响较大
 * EVI 通过引入蓝光波段和校正系数，减轻了这两个问题。
 *
 * 【典型值域】：[-1, 1]，但理论无上下界
 */
inline std::unique_ptr<SatelliteImage> evi(const SatelliteImage& image,
                                            int nirBand, int redBand, int blueBand) {
    if (nirBand < 0 || nirBand >= image.getBandCount() ||
        redBand < 0 || redBand >= image.getBandCount() ||
        blueBand < 0 || blueBand >= image.getBandCount()) {
        throw std::out_of_range("Algorithms::evi() - 波段索引越界！");
    }

    auto result = std::make_unique<SatelliteImage>(
        "EVI_" + image.getName(),
        image.getRows(), image.getCols(), 1,
        image.getSatelliteName(),
        image.getResolution(),
        image.getOriginX(), image.getOriginY()
    );
    result->setBandNames({"EVI"});

    for (int r = 0; r < image.getRows(); ++r) {
        for (int c = 0; c < image.getCols(); ++c) {
            double nir  = image.pixel(nirBand, r, c);
            double red  = image.pixel(redBand, r, c);
            double blue = image.pixel(blueBand, r, c);

            double denom = nir + 6.0 * red - 7.5 * blue + 1.0;
            if (denom == 0.0) {
                result->pixel(0, r, c) = -9999.0;
            } else {
                result->pixel(0, r, c) = 2.5 * (nir - red) / denom;
            }
        }
    }
    return result;
}

/*
 * calculateStatistics —— 计算影像的统计摘要
 *
 * 返回一个字符串，包含影像的完整统计信息。
 * 可用于报告生成、数据质量检查等。
 */
inline std::string calculateStatistics(const SatelliteImage& image) {
    std::ostringstream oss;
    oss << "影像统计报告\n";
    oss << "============\n";
    oss << "名称: " << image.getName() << "\n";
    oss << "卫星: " << image.getSatelliteName() << "\n";
    oss << "尺寸: " << image.getRows() << "x" << image.getCols()
        << "x" << image.getBandCount() << "\n";
    oss << "分辨率: " << image.getResolution() << "m\n";
    oss << "总像素数: " << image.getSize() << "\n";
    oss << "全影像统计:\n";
    oss << "  最小值: " << image.getMin() << "\n";
    oss << "  最大值: " << image.getMax() << "\n";
    oss << "  平均值: " << image.getMean() << "\n";

    for (int b = 0; b < image.getBandCount(); ++b) {
        oss << "波段 " << b << " 统计:\n";
        oss << "  最小值: " << image.getBandMin(b) << "\n";
        oss << "  最大值: " << image.getBandMax(b) << "\n";
        oss << "  平均值: " << image.getBandMean(b) << "\n";
    }
    return oss.str();
}

/*
 * classifyByThreshold —— 简单阈值分类
 *
 * 将指定波段的像素值按阈值分成多个类别。
 * 返回一个"分类图"影像，每个像素的值代表其类别编号。
 *
 * 【参数】
 *   image      - 输入影像
 *   band       - 要分类的波段索引
 *   thresholds - 阈值列表，如 {0.2, 0.5, 0.8}
 *                像素值 < 0.2 → 类别0
 *                0.2 ≤ 像素值 < 0.5 → 类别1
 *                0.5 ≤ 像素值 < 0.8 → 类别2
 *                像素值 ≥ 0.8 → 类别3
 *
 * 【应用场景】
 *   对 NDVI 结果做阈值分类 → 生成植被覆盖等级图
 */
inline std::unique_ptr<SatelliteImage> classifyByThreshold(
    const SatelliteImage& image, int band,
    const std::vector<double>& thresholds) {

    if (band < 0 || band >= image.getBandCount()) {
        throw std::out_of_range("classifyByThreshold() - 波段索引越界！");
    }

    auto result = std::make_unique<SatelliteImage>(
        "Classified_" + image.getName(),
        image.getRows(), image.getCols(), 1,
        image.getSatelliteName(),
        image.getResolution(),
        image.getOriginX(), image.getOriginY()
    );
    result->setBandNames({"Class"});

    for (int r = 0; r < image.getRows(); ++r) {
        for (int c = 0; c < image.getCols(); ++c) {
            double value = image.pixel(band, r, c);
            int category = 0;
            // 从低到高检查阈值，确定像素的类别
            for (size_t t = 0; t < thresholds.size(); ++t) {
                if (value >= thresholds[t]) {
                    category = static_cast<int>(t) + 1;
                } else {
                    break;  // 已经找到类别，提前退出循环
                }
            }
            result->pixel(0, r, c) = static_cast<double>(category);
        }
    }
    return result;
}

/*
 * calculatePointCloudStats —— 点云统计摘要
 */
inline std::string calculatePointCloudStats(const PointCloudData& cloud) {
    std::ostringstream oss;
    oss << "点云统计报告\n";
    oss << "============\n";
    oss << "名称: " << cloud.getName() << "\n";
    oss << "总点数: " << cloud.getPointCount() << "\n";
    oss << "密度: " << cloud.getDensity() << " 点/㎡\n";
    oss << "X范围: [" << cloud.getMinX() << ", " << cloud.getMaxX() << "]\n";
    oss << "Y范围: [" << cloud.getMinY() << ", " << cloud.getMaxY() << "]\n";
    oss << "Z范围: [" << cloud.getMinZ() << ", " << cloud.getMaxZ() << "]\n";
    oss << "平均Z: " << cloud.getMeanZ() << "\n";
    oss << "Z标准差: " << cloud.getStdDevZ() << "\n";
    oss << "平均强度: " << cloud.getMeanIntensity() << "\n";
    return oss.str();
}

}  // namespace RemoteSensingAlgorithms

#endif  // ALGORITHMS_H
