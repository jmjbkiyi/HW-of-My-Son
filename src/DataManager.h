/*
 * DataManager.h —— 模板数据管理类
 *
 * 【白话理解 —— DataManager 是"数据大管家"】
 * 在一个遥感数据处理系统中，可能会有很多数据对象：几张卫星影像、
 * 几个点云、一些分析结果。DataManager 的作用就是把这些散乱的数据
 * 组织起来，像一个"数据库"一样统一管理。
 *
 * 它的核心职责：
 *   1. 存放数据    —— 用 STL 容器统一保管所有数据对象
 *   2. 查找数据    —— 按名称、类型、索引快速定位
 *   3. 增删数据    —— 添加新数据、移除不需要的数据
 *   4. 展示数据    —— 一键列出所有数据的基本信息
 *
 * 【为什么 DataManager 是模板类？】
 * template <typename T> 允许 DataManager 针对不同的数据类型进行
 * "类型安全"的管理。比如：
 *   DataManager<SatelliteImage> imgMgr;  // 只管理卫星影像
 *   DataManager<DataObject>      allMgr;  // 管理所有类型（多态）
 *
 * 默认模板参数 T = DataObject，表示"管理所有数据类型"。
 *
 * 【智能指针管理 —— shared_ptr】
 * DataManager 使用 std::shared_ptr<DataObject> 来存储数据。
 * shared_ptr 是 C++11 引入的"共享所有权"智能指针：
 *   - 多个 shared_ptr 可以指向同一个对象
 *   - 内部有一个"引用计数器"（reference count）
 *   - 每次拷贝 shared_ptr，计数器 +1
 *   - 每次销毁 shared_ptr，计数器 -1
 *   - 当计数器归零时，自动 delete 对象
 *
 * 对比 raw 指针（new/delete）：
 *   DataObject* p = new SatelliteImage(...);
 *   // 如果忘记 delete p，内存泄漏
 *   // 如果 delete p 后又使用 p，悬空指针
 * shared_ptr 完全避免了这两个问题。
 */

#ifndef DATAMANAGER_H
#define DATAMANAGER_H

#include "DataObject.h"
#include <vector>
#include <map>
#include <string>
#include <memory>
#include <algorithm>
#include <iostream>
#include <stdexcept>

/*
 * 模板类 DataManager<T>
 *
 * 【模板参数 T】
 * T 代表"主要管理的数据类型"，默认是 DataObject。
 * 如果指定为 SatelliteImage，则可以通过 addTyped() 方法
 * 进行类型安全的添加（编译期检查类型）。
 *
 * 【存储结构】
 * 内部使用两个容器：
 *   1. std::vector<shared_ptr<DataObject>> —— 按添加顺序存储
 *   2. std::map<std::string, shared_ptr<DataObject>> —— 按名称索引
 * 两个容器共享同一组 shared_ptr（引用计数正确管理生命周期）
 */
template <typename T = DataObject>
class DataManager {
private:
    /*
     * 数据存储容器
     *
     * shared_ptr<DataObject> —— 共享所有权的智能指针
     * 使用 shared_ptr 意味着 DataManager 和外部代码可以"共享"
     * 对数据对象的所有权。对象会在最后一个 shared_ptr 被销毁时
     * 自动释放——不会早释（悬空指针），不会忘释（内存泄漏）。
     */
    std::vector<std::shared_ptr<DataObject>> dataList_;

    /*
     * 按名称索引的映射表
     *
     * std::map 是"有序字典"——按键（这里是名称）排序的键值对集合。
     * 查找效率：O(log n)，内部实现为红黑树（一种自平衡二叉搜索树）。
     *
     * 如果需要 O(1) 查找效率，可以用 unordered_map（哈希表），
     * 但 map 的有序性使遍历时按名称排序输出，展示效果更好。
     */
    std::map<std::string, std::shared_ptr<DataObject>> nameIndex_;

public:
    /*
     * 默认构造函数
     * vector 和 map 自动初始化为空，无需显式操作
     */
    DataManager() = default;

    /*
     * 析构函数
     * = default 即可——当 DataManager 销毁时：
     *   1. vector 销毁 → 每个 shared_ptr 销毁 → 引用计数 -1
     *   2. map 销毁 → 每个 shared_ptr 销毁 → 引用计数 -1
     *   3. 如果引用计数归零 → 自动 delete 数据对象
     * 整个过程不需要手动写一行清理代码！
     *
     * 这就是"RAII"（Resource Acquisition Is Initialization）原则：
     * 资源在构造时获取，在析构时自动释放。
     * 智能指针是 RAII 最经典的体现。
     */
    ~DataManager() = default;

    /*
     * 禁止拷贝
     *
     * 【为什么禁止拷贝？】
     * DataManager 管理着一大批数据对象，如果允许拷贝，两个 Manager
     * 通过 shared_ptr 共享同一组对象——这在逻辑上会造成混乱：
     * "谁才是真正的管理者？"
     *
     * = delete 告诉编译器："不要生成拷贝构造和拷贝赋值"。
     * 如果外部代码尝试拷贝，编译阶段就会报错——提前发现设计问题。
     */
    DataManager(const DataManager&) = delete;
    DataManager& operator=(const DataManager&) = delete;

    /*
     * 允许移动（Move）
     * 移动操作把资源从一个 Manager "搬"到另一个，高效且语义清晰。
     *
     * noexcept 关键字：告诉编译器这个函数不会抛异常，
     * 让 vector 在扩容时可以安全使用移动（而非拷贝）。
     */
    DataManager(DataManager&&) noexcept = default;
    DataManager& operator=(DataManager&&) noexcept = default;

    /* ─────────────────────────────────────────────
     * 数据操作方法
     * ───────────────────────────────────────────── */

    /*
     * 添加数据（通用版 —— 接受任何 DataObject 派生类）
     *
     * 【参数】
     * data - unique_ptr<DataObject>（右值引用）
     *        使用 unique_ptr 作为参数，表达了"所有权转移"的语义：
     *        调用者把数据"交"给 DataManager，调用者之后不能再访问。
     *
     * 【为什么参数是 unique_ptr&& 而不是 shared_ptr？】
     * unique_ptr → shared_ptr 的转换是单向的（可以升级，不能降级）。
     * 让调用者持有 unique_ptr（独占），交给 Manager 时转为 shared_ptr
     * （共享），这是一个自然的"所有权传递"流程。
     *
     * 【std::move 的作用】
     * unique_ptr 不能拷贝，只能移动。std::move 把参数转为"右值引用"，
     * 触发 unique_ptr 的移动构造——所有权转移。
     */
    void addData(std::unique_ptr<DataObject> data) {
        if (!data) {
            throw std::invalid_argument("DataManager::addData() - 不能添加空指针！");
        }

        // unique_ptr → shared_ptr 转换（所有权从独占变成共享）
        auto shared = std::shared_ptr<DataObject>(std::move(data));

        const std::string& name = shared->getName();
        if (nameIndex_.find(name) != nameIndex_.end()) {
            throw std::runtime_error(
                "DataManager::addData() - 名称 '" + name + "' 已存在！请使用唯一名称。");
        }

        dataList_.push_back(shared);     // 拷贝 shared_ptr → 引用计数 +1
        nameIndex_[name] = shared;       // 拷贝 shared_ptr → 引用计数 +1
        // 现在有三个 shared_ptr 指向同一对象：shared、dataList_中的、nameIndex_中的
        // 函数结束时 shared 销毁 → 引用计数 -1
        // 最终两个 shared_ptr 持有该对象 → 引用计数 = 2
    }

    /*
     * 类型安全添加（模板版本）
     * 只接受 T 类型或其派生类的对象
     */
    void addTyped(std::unique_ptr<T> data) {
        // unique_ptr<T> 可以隐式转换为 unique_ptr<DataObject>
        addData(std::unique_ptr<DataObject>(std::move(data)));
    }

    /*
     * 按索引获取数据
     *
     * 返回 shared_ptr<DataObject>，调用者参与共享所有权。
     * 如果调用者不需要所有权，应该用 getDataRef() 返回引用。
     */
    std::shared_ptr<DataObject> getData(size_t index) const {
        if (index >= dataList_.size()) {
            throw std::out_of_range(
                "DataManager::getData() - 索引越界！索引=" +
                std::to_string(index) + " 总数=" + std::to_string(dataList_.size()));
        }
        return dataList_[index];  // 拷贝 shared_ptr → 引用计数 +1
    }

    /*
     * 按名称获取数据
     */
    std::shared_ptr<DataObject> getData(const std::string& name) const {
        auto it = nameIndex_.find(name);
        if (it == nameIndex_.end()) {
            throw std::runtime_error(
                "DataManager::getData() - 未找到名称 '" + name + "' 的数据！");
        }
        return it->second;
    }

    /*
     * 按名称移除数据
     *
     * 从 vector 中移除使用 erase-remove 惯用法：
     *   std::remove_if 把要删除的元素移到末尾
     *   vector::erase 真正删除
     *
     * 从 map 中移除使用 erase(key)
     */
    void removeData(const std::string& name) {
        auto mapIt = nameIndex_.find(name);
        if (mapIt == nameIndex_.end()) {
            throw std::runtime_error(
                "DataManager::removeData() - 未找到名称 '" + name + "' 的数据！");
        }

        auto shared = mapIt->second;
        nameIndex_.erase(mapIt);  // 从 map 中删除 → 引用计数 -1

        // erase-remove 惯用法：从 vector 中删除
        dataList_.erase(
            std::remove_if(dataList_.begin(), dataList_.end(),
                [&shared](const std::shared_ptr<DataObject>& ptr) {
                    return ptr == shared;  // shared_ptr 的 == 比较指向的对象地址
                }),
            dataList_.end()
        );
    }

    /*
     * 显示所有数据
     *
     * 【const 成员函数保证】
     * 这个函数不会修改任何成员变量，所以加 const 修饰。
     */
    void displayAll() const {
        std::cout << "\n╔══════════════════════════════════════╗\n";
        std::cout << "║    DataManager 数据目录 (" << dataList_.size() << " 项) ║\n";
        std::cout << "╚══════════════════════════════════════╝\n";

        for (size_t i = 0; i < dataList_.size(); ++i) {
            std::cout << "[" << i << "] ";
            dataList_[i]->display();
        }

        if (dataList_.empty()) {
            std::cout << "  (空 —— 还没有添加任何数据)\n";
        }
    }

    /*
     * 获取数据总数
     */
    size_t getCount() const { return dataList_.size(); }

    /*
     * 判断是否为空
     */
    bool isEmpty() const { return dataList_.empty(); }

    /*
     * 导出所有数据摘要
     */
    std::string exportAll() const {
        std::ostringstream oss;
        oss << "DataManager 导出报告\n";
        oss << "====================\n";
        oss << "数据总数: " << dataList_.size() << "\n\n";
        for (size_t i = 0; i < dataList_.size(); ++i) {
            oss << "--- 数据 " << (i + 1) << " ---\n";
            oss << dataList_[i]->exportData() << "\n";
        }
        return oss.str();
    }
};

#endif  // DATAMANAGER_H
