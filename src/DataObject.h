/*
 * DataObject.h — 数据抽象基类
 *
 * 【白话理解 —— 什么是抽象基类？】
 * 想象你在管理一个遥感数据库，里面可能有卫星影像、点云数据、矢量地图
 * 等各种类型的数据。虽然它们具体内容不同，但有些操作是"共通的"：
 *   - 都需要能"展示自己"（display）
 *   - 都需要能"克隆一份"（clone）
 *   - 都需要能"导出数据"（exportData）
 *   - 都需要能"报告大小"（getSize）
 *
 * DataObject 就定义了这四个"共同操作"的模板，但它自己不实现——因为
 * 它根本不知道"卫星影像"和"点云数据"具体怎么展示自己。它只是说：
 * "所有继承我的子类，必须实现这四个功能，否则你就不能被创建出来。"
 *
 * 【抽象类的"宪法"地位】
 * 一旦一个类包含纯虚函数（= 0），它就变成了"抽象类"（Abstract Class）。
 * 抽象类的核心特性：
 *   1. 不能直接实例化（DataObject obj; ← 编译错误！）
 *   2. 只能作为"基类"被子类继承
 *   3. 子类必须实现所有纯虚函数，否则子类也是抽象类
 *
 * 这就像"宪法"规定了公民的基本义务，每个具体的数据类型必须"履行"这些
 * 义务（实现纯虚函数），否则就不能"诞生"（不能实例化）。
 *
 * 【多态与虚函数表】
 * 当你写：
 *   DataObject* ptr = new SatelliteImage(...);
 *   ptr->display();  // 调用的是 SatelliteImage::display()，不是 DataObject::display()
 *
 * 这种"同一个指针，根据指向的实际对象类型调用不同函数"的行为，
 * 就是"多态"（Polymorphism —— 同一个接口，多种形态）。
 *
 * C++ 底层通过"虚函数表"（vtable）来实现多态：每个包含虚函数的类
 * 都有一个隐藏的"函数指针数组"，运行时通过查表找到正确的函数。
 *
 * 【为什么析构函数必须是 virtual？】
 * 这是 C++ 中最重要的内存安全规则之一。考虑以下场景：
 *   DataObject* ptr = new SatelliteImage(...);
 *   delete ptr;  // ⚠️ 如果析构函数不是 virtual，只调用 DataObject::~DataObject()
 *                //    SatelliteImage 独有的资源不会被释放 → 内存泄漏！
 * 加上 virtual 后：delete ptr 时通过 vtable 找到 SatelliteImage::~SatelliteImage()，
 * 先析构 SatelliteImage 部分，再析构 DataObject 部分，层层释放，滴水不漏。
 */

#ifndef DATAOBJECT_H
#define DATAOBJECT_H

#include <string>
#include <memory>
#include <iostream>

/*
 * DataObject —— 所有遥感数据类型的"灵魂契约"
 *
 * 【public 继承的含义】
 * class SatelliteImage : public DataObject { ... };
 *                       ↑
 *                       +-- public 继承：基类的 public 成员在派生类中保持 public
 *                          这是最常见的继承方式，表达的是 is-a 关系
 *                          （卫星影像 is-a 数据对象）
 *
 * protected 继承和 private 继承较少使用，表达的是"用基类来实现"的关系
 * （has-a / is-implemented-in-terms-of），不是这里讨论的重点。
 */
class DataObject {
protected:
    /*
     * 【protected 访问控制 —— "家族秘密"】
     * protected 成员：
     *   - 外部代码访问不到（和 private 一样）
     *   - 但派生类（子类）可以访问（和 private 不同！）
     *
     * 如果写成 private，子类就访问不到 dataName_ 了。
     * 这三个属性是所有遥感数据都需要的"身份证信息"。
     */
    std::string dataName_;   // 数据名称，如 "北京地区Landsat8影像"
    std::string dataType_;   // 数据类型，如 "卫星影像"、"点云数据"
    size_t      dataSize_;   // 数据量大小（字节数 / 点数 / 像素数）

public:
    /* ─────────────────────────────────────────────
     * 构造函数
     * ───────────────────────────────────────────── */

    /*
     * 默认构造函数
     * 初始化三个基础属性。dataSize_ 初始化为 0 是合理的默认值。
     */
    DataObject();

    DataObject(const std::string& name, const std::string& type, size_t size);

    virtual ~DataObject();

    /* ─────────────────────────────────────────────
     * 【四大纯虚函数 —— 派生类的"强制任务"】
     *
     * 纯虚函数的语法：virtual 返回类型 函数名() const = 0;
     *                                            ↑
     *                                            +-- = 0 是"纯虚函数"的标志
     *                                            就像对派生类说："这活我不干，你来干"
     *
     * 如果不写 = 0 而写成 {}（空函数体），那就是"普通虚函数"，
     * 有默认实现，派生类可以选择重写或不重写。
     * 加上 = 0 后，派生类必须重写，否则：
     *   - 派生类也变成抽象类
     *   - 不能实例化
     *   - 编译器会直接报错
     * ───────────────────────────────────────────── */

    /*
     * display()：在控制台打印数据的基本信息
     * 每个数据类型展示自己的方式不同：
     *   - 卫星影像：显示行列数、波段数、空间分辨率等
     *   - 点云数据：显示点数、范围坐标、密度等
     */
    virtual void display() const = 0;

    /*
     * clone()：深拷贝——"克隆一个一模一样的我"
     *
     * 【深拷贝 vs 浅拷贝（重要概念）】
     * 浅拷贝：只拷贝指针的值（地址），两个对象指向同一块内存
     *   如果把一个对象删了，另一个的指针就悬空了——危险！
     * 深拷贝：连同指针指向的内容一起复制，两个对象拥有独立的内存
     *   互不影响，安全！
     *
     * clone() 返回 unique_ptr<DataObject>，意味着：
     *   调用者获得这个新对象的"独占所有权"（unique_ptr 保证只有一个
     *   指针拥有这个对象，不能拷贝只能移动，避免所有权混乱）。
     *
     * 【unique_ptr vs shared_ptr】
     * unique_ptr：独占所有权，像房产证上的唯一房主
     * shared_ptr：共享所有权，像合租室友——最后一个退租的人关灯
     * 这里 clone() 返回 unique_ptr，因为新克隆的对象所有权应该明确传给调用者。
     */
    virtual std::unique_ptr<DataObject> clone() const = 0;

    /*
     * exportData()：将数据导出为字符串格式
     * 用于文件保存、报告生成等
     */
    virtual std::string exportData() const = 0;

    /*
     * getSize()：返回数据量大小
     * 派生类根据自己的实际情况返回：
     *   - 影像：rows * cols * bands
     *   - 点云：点的个数
     */
    virtual size_t getSize() const = 0;

    /* ─────────────────────────────────────────────
     * 普通公共方法（非虚 —— 所有派生类行为一致）
     * ───────────────────────────────────────────── */

    const std::string& getName() const { return dataName_; }
    const std::string& getType() const { return dataType_; }

    void setName(const std::string& name) { dataName_ = name; }
    void setType(const std::string& type) { dataType_ = type; }
};

#endif  // DATAOBJECT_H
