/*
 * DataExporter.h —— 数据导出器（友元类）
 *
 * 【白话理解 —— 什么是"友元"（friend）？】
 * 正常情况下，类的 private 成员就像"家庭隐私"——外部任何人都访问不到。
 * 但有时候，某个"值得信任的外部类/函数"需要访问这些隐私。比如：
 *   - DataExporter 需要读取影像的原始像素数据来生成报告
 *   - 但不能让每个人都直接访问 pixels_（破坏封装）
 *
 * 解决方案：把 DataExporter 声明为 SatelliteImage 的"朋友"（friend）。
 * 就好像给了 DataExporter 一把"钥匙"，让它能进入私有区域。
 *
 * 【友元的争议与使用原则】
 * 有些人认为 friend 破坏了封装性——这有一定道理。
 * 但有时候 friend 是"最不坏的选择"：
 *   - 如果把内部数据全改成 public → 封装彻底沦陷
 *   - 如果为每个外部访问写 getter/setter → 接口臃肿
 *   - 使用 friend → 只给一个特定类开"后门"，最小化暴露面
 *
 * 经典的友元案例：ostream& operator<< 几乎总是类的 friend。
 *
 * 【DataExporter 的设计】
 * DataExporter 不存储数据，它是一个"工具类"（Utility Class），
 * 提供各种导出功能的静态方法。使用方式：
 *   DataExporter::exportToConsole(image);
 *   DataExporter::exportToFile(image, "output.txt");
 *
 * 【注意：由于友元关系】
 * DataExporter 需要在它作为 friend 的类定义之后才能实现。
 * 因为只有类定义中声明了 friend，DataExporter 才能访问私有成员。
 * 这也是为什么 DataExporter 放在最后——它依赖所有其他类的完整定义。
 */

#ifndef DATAEXPORTER_H
#define DATAEXPORTER_H

#include "DataObject.h"
#include "SatelliteImage.h"
#include "PointCloudData.h"
#include "DataManager.h"
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <memory>

/*
 * DataExporter —— 静态工具类
 *
 * 【为什么所有方法都是 static？】
 * DataExporter 不保存自己的状态（无数据成员），它只是一个"工具箱"。
 * 静态方法可以直接通过 类名::方法名() 调用，不需要先创建对象：
 *   DataExporter::exportToConsole(*image);
 * 这比先 DataExporter exp; exp.exportToConsole(...); 更简洁。
 *
 * 【禁止实例化】
 * 构造函数为 private，外部代码无法创建 DataExporter 实例。
 * 这强制所有使用都通过静态方法进行。
 */
class DataExporter {
private:
    // 私有构造函数 —— 禁止外部实例化
    DataExporter() = delete;

public:
    /* ─────────────────────────────────────────────
     * 控制台导出
     * ───────────────────────────────────────────── */

    /*
     * 导出到控制台（打印详细信息）
     *
     * 【const DataObject& 参数】
     * 通过基类引用传入，利用多态——同一段代码可以处理
     * SatelliteImage、PointCloudData、以及未来的任何新数据类型。
     */
    static void exportToConsole(const DataObject& data) {
        data.display();
    }

    /*
     * 批量导出到控制台
     */
    static void exportAllToConsole(const DataManager<>& manager) {
        manager.displayAll();
    }

    /* ─────────────────────────────────────────────
     * 文件导出
     * ───────────────────────────────────────────── */

    /*
     * 导出为文本文件
     * 利用 DataObject 的 exportData() 虚函数实现多态导出
     */
    static void exportToFile(const DataObject& data, const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("DataExporter::exportToFile() - 无法打开文件: " + filename);
        }

        // 通过虚函数 exportData() 获取数据，体现了多态的价值
        // 不管 data 实际是 SatelliteImage 还是 PointCloudData，
        // 都会调用对应类型的 exportData() 实现
        file << data.exportData();
        file.close();
        std::cout << "[DataExporter] 数据已导出到: " << filename << "\n";
    }

    /*
     * 导出 SatelliteImage 的统计报告到文件
     *
     * 这里直接使用 SatelliteImage 的引用（而非 DataObject），
     * 因为需要访问影像特有的统计方法（getMin、getMax 等）。
     */
    static void exportImageReport(const SatelliteImage& image,
                                   const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("DataExporter::exportImageReport() - 无法打开文件: " + filename);
        }

        file << "========================================\n";
        file << "  卫星影像详细报告\n";
        file << "========================================\n";
        file << "名称:       " << image.getName() << "\n";
        file << "卫星:       " << image.getSatelliteName() << "\n";
        file << "尺寸:       " << image.getRows() << " x "
                           << image.getCols() << " x "
                           << image.getBandCount() << "\n";
        file << "分辨率:     " << image.getResolution() << " m\n";
        file << "总像素数:   " << image.getSize() << "\n";
        file << "----------------------------------------\n";
        file << "统计信息:\n";
        file << "  全影像最小值: " << image.getMin() << "\n";
        file << "  全影像最大值: " << image.getMax() << "\n";
        file << "  全影像平均值: " << image.getMean() << "\n";

        for (int b = 0; b < image.getBandCount(); ++b) {
            file << "  波段 " << b << ":\n";
            file << "    最小值=" << image.getBandMin(b)
                 << " 最大值=" << image.getBandMax(b)
                 << " 平均值=" << image.getBandMean(b) << "\n";
        }
        file << "========================================\n";
        file.close();
        std::cout << "[DataExporter] 影像报告已导出到: " << filename << "\n";
    }

    /*
     * 导出点云报告到文件
     */
    static void exportCloudReport(const PointCloudData& cloud,
                                   const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("DataExporter::exportCloudReport() - 无法打开文件: " + filename);
        }

        file << "========================================\n";
        file << "  点云数据详细报告\n";
        file << "========================================\n";
        file << "名称:       " << cloud.getName() << "\n";
        file << "总点数:     " << cloud.getPointCount() << "\n";
        file << "点密度:     " << cloud.getDensity() << " 点/m²\n";
        file << "X范围:      [" << cloud.getMinX() << ", " << cloud.getMaxX() << "]\n";
        file << "Y范围:      [" << cloud.getMinY() << ", " << cloud.getMaxY() << "]\n";
        file << "Z范围:      [" << cloud.getMinZ() << ", " << cloud.getMaxZ() << "]\n";
        file << "平均高程:   " << cloud.getMeanZ() << " m\n";
        file << "高程标准差: " << cloud.getStdDevZ() << " m\n";
        file << "平均强度:   " << cloud.getMeanIntensity() << "\n";
        file << "========================================\n";
        file.close();
        std::cout << "[DataExporter] 点云报告已导出到: " << filename << "\n";
    }

    /*
     * 导出 CSV 格式的像素数据（用于在其他软件中分析）
     *
     * CSV（逗号分隔值）是数据交换的通用格式，Excel、Python pandas
     * 等工具都可以直接读取。
     */
    static void exportImageCSV(const SatelliteImage& image,
                                const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("DataExporter::exportImageCSV() - 无法打开文件: " + filename);
        }

        // CSV 表头
        file << "波段,行,列,值\n";
        for (int b = 0; b < image.getBandCount(); ++b) {
            for (int r = 0; r < image.getRows(); ++r) {
                for (int c = 0; c < image.getCols(); ++c) {
                    file << b << "," << r << "," << c << ","
                         << image.pixel(b, r, c) << "\n";
                }
            }
        }
        file.close();
        std::cout << "[DataExporter] CSV数据已导出到: " << filename << "\n";
    }

    /*
     * 导出点云为 XYZ 格式（简单的文本格式，每行一个点）
     * CloudCompare、QGIS 等工具可以直接导入 XYZ 格式
     */
    static void exportCloudXYZ(const PointCloudData& cloud,
                                const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("DataExporter::exportCloudXYZ() - 无法打开文件: " + filename);
        }

        file << "# X Y Z Intensity\n";
        for (size_t i = 0; i < cloud.getPointCount(); ++i) {
            const Point3D& pt = cloud.getPoint(i);
            file << pt.x << " " << pt.y << " " << pt.z << " " << pt.intensity << "\n";
        }
        file.close();
        std::cout << "[DataExporter] XYZ点云已导出到: " << filename << "\n";
    }

    /*
     * 综合报告 —— 将 Manager 中所有数据导出到单个报告文件
     */
    static void exportFullReport(const DataManager<>& manager,
                                  const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("DataExporter::exportFullReport() - 无法打开文件: " + filename);
        }

        file << manager.exportAll();
        file.close();
        std::cout << "[DataExporter] 综合报告已导出到: " << filename << "\n";
    }
};

#endif  // DATAEXPORTER_H
