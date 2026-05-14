/*
 * PointCloudData.cpp —— LIDAR 点云数据类的实现
 */

#include "PointCloudData.h"
#include <random>
#include <cmath>

/* ════════════════════════════════════════════════
 * 一、构造函数
 * ════════════════════════════════════════════════ */

PointCloudData::PointCloudData()
    : DataObject("未命名点云", "PointCloud", 0)
    , minX_(0.0), maxX_(0.0)
    , minY_(0.0), maxY_(0.0)
    , minZ_(0.0), maxZ_(0.0)
    , sensorType_("LIDAR")
    , pointDensity_(0.0)
{
}

PointCloudData::PointCloudData(const std::string& name,
                               const std::string& sensorType,
                               double density)
    : DataObject(name, "PointCloud", 0)
    , minX_(0.0), maxX_(0.0)
    , minY_(0.0), maxY_(0.0)
    , minZ_(0.0), maxZ_(0.0)
    , sensorType_(sensorType)
    , pointDensity_(density)
{
}

/* ════════════════════════════════════════════════
 * 二、DataObject 纯虚函数实现
 * ════════════════════════════════════════════════ */

void PointCloudData::display() const {
    std::cout << "\n==========================================\n";
    std::cout << "  点云数据 —— " << dataName_ << "\n";
    std::cout << "==========================================\n";
    std::cout << "  传感器类型: " << sensorType_ << "\n";
    std::cout << "  总点数:     " << points_.size() << "\n";
    std::cout << "  点密度:     " << pointDensity_ << " 点/m²\n";
    std::cout << "  空间范围:\n";
    std::cout << "    X: [" << minX_ << " ~ " << maxX_ << "] (范围: " << maxX_ - minX_ << "m)\n";
    std::cout << "    Y: [" << minY_ << " ~ " << maxY_ << "] (范围: " << maxY_ - minY_ << "m)\n";
    std::cout << "    Z: [" << minZ_ << " ~ " << maxZ_ << "] (范围: " << maxZ_ - minZ_ << "m)\n";
    std::cout << "  平均高程:   " << getMeanZ() << " m\n";
    std::cout << "  高程标准差: " << getStdDevZ() << " m\n";
    std::cout << "  平均强度:   " << getMeanIntensity() << "\n";
    std::cout << "==========================================\n";
}

std::unique_ptr<DataObject> PointCloudData::clone() const {
    return std::make_unique<PointCloudData>(*this);
}

std::string PointCloudData::exportData() const {
    std::ostringstream oss;
    oss << "# 点云导出数据\n";
    oss << "名称: " << dataName_ << "\n";
    oss << "传感器: " << sensorType_ << "\n";
    oss << "点数: " << points_.size() << "\n";
    oss << "密度: " << pointDensity_ << " 点/m²\n";
    oss << "范围: X[" << minX_ << "," << maxX_ << "] "
        << "Y[" << minY_ << "," << maxY_ << "] "
        << "Z[" << minZ_ << "," << maxZ_ << "]\n";
    oss << "平均高程: " << getMeanZ() << "m\n";
    oss << "高程标准差: " << getStdDevZ() << "m\n";
    return oss.str();
}

/* ════════════════════════════════════════════════
 * 三、包围盒更新
 *
 * 【包围盒算法】
 * 遍历所有点，找到每个坐标轴上的最小值和最大值。
 * 初始值设为"第一点"的值——这样即使只有一个点，包围盒也正确。
 *
 * 如果没有点，包围盒保持不变（保持上次的值或0）。
 * ════════════════════════════════════════════════ */

void PointCloudData::updateBounds() {
    if (points_.empty()) return;

    // 用第一个点初始化所有边界值
    minX_ = maxX_ = points_[0].x;
    minY_ = maxY_ = points_[0].y;
    minZ_ = maxZ_ = points_[0].z;

    // 遍历所有点，更新边界
    for (const auto& pt : points_) {
        if (pt.x < minX_) minX_ = pt.x;
        if (pt.x > maxX_) maxX_ = pt.x;
        if (pt.y < minY_) minY_ = pt.y;
        if (pt.y > maxY_) maxY_ = pt.y;
        if (pt.z < minZ_) minZ_ = pt.z;
        if (pt.z > maxZ_) maxZ_ = pt.z;
    }
}

/* ════════════════════════════════════════════════
 * 四、点操作
 * ════════════════════════════════════════════════ */

void PointCloudData::addPoint(const Point3D& point) {
    points_.push_back(point);  // 拷贝 point 并添加到 vector 末尾
    // push_back 会触发 vector 的扩容（如果需要），扩容时可能拷贝所有已有元素
    updateBounds();            // 更新包围盒
    dataSize_ = points_.size();
}

void PointCloudData::addPoint(double x, double y, double z, double intensity) {
    /*
     * emplace_back 和 push_back 的区别：
     *   push_back：先构造临时对象，再拷贝到 vector 末尾
     *   emplace_back：直接在 vector 末尾构造对象，省去临时对象的开销
     *
     * 这里用 emplace_back 更高效——直接在 vector 内部"盖好"Point3D，
     * 避免了"盖好→搬过去"两步操作。
     */
    points_.emplace_back(x, y, z, intensity);
    updateBounds();
    dataSize_ = points_.size();
}

void PointCloudData::addPoints(const std::vector<Point3D>& points) {
    /*
     * insert 比循环 push_back 更高效
     * 因为 insert 内部可以一次性分配好需要的所有内存，
     * 而循环 push_back 可能触发多次扩容（每次扩容都重新分配+拷贝）。
     */
    points_.insert(points_.end(), points.begin(), points.end());
    updateBounds();
    dataSize_ = points_.size();
}

const Point3D& PointCloudData::getPoint(size_t index) const {
    if (index >= points_.size()) {
        throw std::out_of_range("PointCloudData::getPoint() - 点索引越界！");
    }
    return points_[index];
}

/* ════════════════════════════════════════════════
 * 五、随机点云生成
 *
 * 生成模拟地形点云，用于测试。
 * 模拟思路：
 *   x, y 在指定范围内均匀分布
 *   z 带一点"地形起伏"的模拟：在基准面上叠加低频正弦波 + 随机噪声
 * 这样生成的点云看起来有点像真实的地形表面。
 * ════════════════════════════════════════════════ */

void PointCloudData::generateRandom(int numPoints,
                                    double xRange, double yRange,
                                    double zMin, double zMax) {
    std::mt19937 rng(42);  // 固定种子，可重现
    std::uniform_real_distribution<double> xDist(0.0, xRange);
    std::uniform_real_distribution<double> yDist(0.0, yRange);
    std::uniform_real_distribution<double> noise(-2.0, 2.0);  // 随机噪声
    std::uniform_real_distribution<double> intensDist(0.0, 255.0);

    points_.clear();
    points_.reserve(numPoints);  // 预分配内存，避免多次扩容

    double zRange = zMax - zMin;
    double zMid = (zMin + zMax) / 2.0;

    for (int i = 0; i < numPoints; ++i) {
        double x = xDist(rng);
        double y = yDist(rng);

        /*
         * 模拟地形：叠加两个不同频率的正弦波 + 随机噪声
         * 这样 z 值在空间上呈现"波状起伏"，像真实地形的简化版本。
         *
         * std::sin(x / 10.0)：低频起伏（模拟大山趋势）
         * std::sin(x / 3.0) * 5.0：高频小起伏（模拟局部地貌）
         */
        double z = zMid
                   + std::sin(x / 10.0) * std::sin(y / 10.0) * zRange * 0.3
                   + std::sin(x / 3.0) * std::sin(y / 3.0) * 5.0
                   + noise(rng);

        // 确保 z 在合理范围内
        if (z < zMin) z = zMin;
        if (z > zMax) z = zMax;

        double intensity = intensDist(rng);
        points_.emplace_back(x, y, z, intensity);
    }

    updateBounds();
    dataSize_ = points_.size();

    // 更新点密度（假设在 xRange × yRange 的区域内）
    if (xRange > 0 && yRange > 0) {
        pointDensity_ = static_cast<double>(numPoints) / (xRange * yRange);
    }
}

/* ════════════════════════════════════════════════
 * 六、统计方法
 * ════════════════════════════════════════════════ */

double PointCloudData::getMeanZ() const {
    if (points_.empty()) return 0.0;
    double sum = 0.0;
    for (const auto& pt : points_) {
        sum += pt.z;
    }
    return sum / static_cast<double>(points_.size());
}

double PointCloudData::getStdDevZ() const {
    if (points_.empty()) return 0.0;
    double mean = getMeanZ();
    double sumSq = 0.0;
    for (const auto& pt : points_) {
        double diff = pt.z - mean;
        sumSq += diff * diff;
    }
    /*
     * 标准差 = sqrt(方差) = sqrt(Σ(x-μ)² / n)
     * 这是"总体标准差"（除以 n），不是"样本标准差"（除以 n-1）
     */
    return std::sqrt(sumSq / static_cast<double>(points_.size()));
}

double PointCloudData::getMeanIntensity() const {
    if (points_.empty()) return 0.0;
    double sum = 0.0;
    for (const auto& pt : points_) {
        sum += pt.intensity;
    }
    return sum / static_cast<double>(points_.size());
}

/* ════════════════════════════════════════════════
 * 七、文件序列化
 * ════════════════════════════════════════════════ */

void PointCloudData::saveToFile(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件进行写入: " + filename);
    }

    file << "# 点云数据文件\n";
    file << dataName_ << "\n";
    file << sensorType_ << "\n";
    file << points_.size() << "\n";
    file << pointDensity_ << "\n";

    // 写入所有点 (格式: x y z intensity)
    file << "# 点数据 (格式: x y z intensity)\n";
    for (const auto& pt : points_) {
        file << pt.x << " " << pt.y << " " << pt.z << " " << pt.intensity << "\n";
    }

    file.close();
}

void PointCloudData::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件进行读取: " + filename);
    }

    std::string line;
    // 跳过注释行
    do {
        std::getline(file, line);
    } while (!line.empty() && line[0] == '#');

    dataName_ = line;
    std::getline(file, sensorType_);

    size_t numPoints;
    file >> numPoints;
    file >> pointDensity_;
    file.ignore();  // 跳过行尾换行符

    // 跳过注释行
    std::getline(file, line);

    points_.clear();
    points_.reserve(numPoints);

    double x, y, z, intensity;
    for (size_t i = 0; i < numPoints; ++i) {
        file >> x >> y >> z >> intensity;
        points_.emplace_back(x, y, z, intensity);
    }

    updateBounds();
    dataSize_ = points_.size();
    file.close();
}
