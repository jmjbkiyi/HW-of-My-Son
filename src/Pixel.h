/*
 * Pixel.h — 像素模板类
 *
 * 【白话理解】
 * 遥感影像本质上是由一个个"小格子"（像素）拼成的巨大表格。每个像素里
 * 存储了一个或多个数值——比如红光强度值、近红外强度值等，这些数值称为
 * "波段"（Band）。一个像素包含多个波段就叫"多光谱像素"。
 *
 * 打个比方：每个像素就像一个成绩单，上面记录了一个学生的语文、数学、
 * 英语等多科成绩。波段就相当于不同的科目。Pixel 类就是用来管理这份
 * "成绩单"的。
 *
 * 【为什么用模板（template）？】
 * 模板就像是一个"类型占位符"——写代码时先不决定具体是 int 还是 float
 * 还是 double，等到真正用的时候再指定。比如：
 *   Pixel<int>    → 像素值都是整数（如0-255的灰度值）
 *   Pixel<float>  → 像素值是小数（如归一化后的反射率0.0-1.0）
 *   Pixel<double> → 像素值是高精度小数
 * 一份代码，多种类型通用，这就是模板的核心价值。
 *
 * 【本类设计思路】
 * - 内部使用 std::vector<T> 存储各波段值（vector 是STL中的动态数组）
 * - 重载 +、-、*、/ 运算符，让两个像素可以像普通数字一样直接加减乘除
 * - 重载 [] 下标运算符，可以像访问数组一样访问某个波段
 * - 重载比较运算符（==、!=、<等），方便比较两个像素
 * - 重载类型转换运算符，让 Pixel<double> 能自动转成 Pixel<int> 等
 * - 重载 << 流输出运算符，让 cout << pixel 能直接打印像素信息
 */

#ifndef PIXEL_H
#define PIXEL_H

#include <iostream>   // 用于 std::ostream（输出流），重载 << 时需要
#include <vector>     // 用于 std::vector（动态数组），存储波段值
#include <stdexcept>  // 用于 std::out_of_range（越界异常），下标越界时抛出
#include <cmath>      // 用于 fabs 等数学函数，比较浮点数时用到
#include <sstream>    // 用于 std::ostringstream，流输出时格式化字符串

/*
 * 模板类 Pixel<T>
 *
 * 【模板声明语法拆解】
 * template <typename T>
 *   ↑          ↑
 *   |          +-- T 是"类型参数"，就像一个可以填任何类型的空位
 *   +-- template <typename T> 是告诉编译器："下面这个类要使用类型参数T"
 *
 * 【类比】
 * 把 template <typename T> 想象成函数声明里的参数 int x,
 * 只不过 T 代表的不是"值"，而是一种"类型"。
 *
 * class Pixel { ... };
 * 这就定义了一个"类的模板"，还不是真正的类。只有写 Pixel<int> 时，
 * 编译器才会根据模板"拓印"出一份 T 被替换成 int 的真实类代码。
 */
template <typename T>
class Pixel {
private:
    /*
     * 【核心数据成员】
     * std::vector<T> 是 C++ STL（标准模板库）中的"动态数组"。
     * 它和普通数组的区别：
     *   - 普通数组：int arr[10]; ← 大小在编译时固定，不能变
     *   - vector：  vector<int> v; ← 大小可以在运行时动态增减
     *
     * 这里用 vector 存储每个波段的值。比如一个4波段像素：
     * bands_[0] = 红光值, bands_[1] = 绿光值,
     * bands_[2] = 蓝光值, bands_[3] = 近红外值
     */
    std::vector<T> bands_;

public:
    /* ─────────────────────────────────────────────
     * 一、构造函数体系
     * ───────────────────────────────────────────── */

    /*
     * 1.1 默认构造函数
     * 创建一个"空"的像素，没有任何波段（相当于一张白纸）
     *
     * 【语法拆解】
     * Pixel() = default;
     *           ↑
     *           +-- = default 告诉编译器"给我生成一个默认版本就行"
     *           如果不写 = default 而是写 {}（空大括号），效果一样。
     *           使用 = default 的好处是：显式表达意图，而且编译器可能
     *           生成更高效的代码。
     */
    Pixel() = default;

    /*
     * 1.2 指定波段数的构造函数
     * 创建一个有 numBands 个波段的像素，所有波段初始值为 T()（零值）
     *
     * 【语法拆解 - 初始化列表】
     * Pixel(int numBands) : bands_(numBands) {}
     *                      ↑
     *                      +-- 冒号后面的叫"初始化列表"（Initializer List）
     *                      它的作用是：在对象"诞生"的同时，直接给成员变量赋值。
     *
     * 【为什么用初始化列表而不在函数体里写赋值？】
     *   初始化列表：bands_ 在内存中"出生"时就是 numBands 大小
     *   函数体赋值：bands_ 先"出生"（默认构造），然后再被覆写
     *   初始化列表少一步操作，效率更高。对于 vector 这种复杂对象，
     *   初始化列表的优势尤为明显。
     *
     *   bands_(numBands) 调用的是 vector 的"带大小参数的构造函数"，
     *   这会创建 numBands 个元素，每个元素的值是 T()。
     *   T() 是"值初始化"：如果 T 是 int, T() = 0; 如果是 float, T() = 0.0f
     */
    explicit Pixel(int numBands) : bands_(numBands) {}
    /*
     * 【为什么用 explicit？】
     * explicit 关键字禁止编译器做"隐式类型转换"。
     * 如果没有 explicit：
     *   void func(Pixel<int> p);
     *   func(5);  // 编译器会自动把 5 "偷偷"转成 Pixel<int>(5)，这就是隐式转换
     * 加上 explicit 后：
     *   func(5);            // 编译错误！不能隐式转换
     *   func(Pixel<int>(5)); // 必须显式写出转换意图
     * 这能防止很多因为"不小心"导致的 bug。
     */

    /*
     * 1.3 带初始值的构造函数
     * 创建一个有 numBands 个波段的像素，所有波段初始化为 value
     *
     * 【const T& 常量引用传参详解】
     * Pixel(int numBands, const T& value)
     *                    ↑        ↑
     *                    |        +-- & 表示引用传递（传的是原变量的"别名"，
     *                    |            不会拷贝一份新数据，省内存、速度快）
     *                    +-- const 表示"只读锁"，函数体内绝对改不了 value
     *                        const + & 是最佳实践：又快又安全
     *
     * 如果不用引用：Pixel(int n, T value)
     * 调用时会把 value 完整拷贝一份（如果 T 是复杂类型，拷贝代价很大）。
     */
    Pixel(int numBands, const T& value) : bands_(numBands, value) {}

    /*
     * 1.4 使用 vector 直接构造
     * 允许从已有的 vector<T> 创建像素
     */
    explicit Pixel(const std::vector<T>& bands) : bands_(bands) {}

    /*
     * 1.5 拷贝构造函数
     *
     * 【什么是拷贝构造？】
     * 用一个已经存在的对象去"克隆"出一个新对象时调用的函数。
     * Pixel<int> p2(p1);  // 用 p1 拷贝构造 p2
     * Pixel<int> p2 = p1; // 这也是拷贝构造（不是赋值！）
     *
     * 【为什么 = default 就够了？】
     * 这里所有成员都是 vector<T>，而 vector 自己有正确的拷贝构造函数，
     * 所以编译器自动生成的版本就能正确工作（逐成员拷贝）。
     *
     * ⚠️ 如果类里有 new 出来的指针成员，就绝对不能 = default，
     *   因为编译器只会"浅拷贝"指针（拷贝地址），导致两个对象指向同一块内存，
     *   一个释放后另一个就变成"悬空指针"（野指针），这就是著名的
     *   "浅拷贝问题"（Shallow Copy Problem）。
     *   好在我们这里用的是 vector，它自己管理内存，没有指针问题。
     */
    Pixel(const Pixel& other) = default;

    /*
     * 1.6 从不同类型的 Pixel 拷贝构造（类型转换构造）
     * 例如：从 Pixel<int> 构造 Pixel<double>
     *
     * 【语法拆解】
     * template <typename U>
     *            ↑
     *            +-- 这是"成员模板"——在已经是一个模板类的内部
     *                再定义一个模板构造函数。U 是另一个类型参数，
     *                可以和 T 不同。
     *
     * explicit 防止隐式类型转换，让类型转换必须显式写出。
     */
    template <typename U>
    explicit Pixel(const Pixel<U>& other) {
        bands_.resize(other.getBandCount());
        for (int i = 0; i < other.getBandCount(); ++i) {
            /*
             * static_cast<T>：显式类型转换
             * 把 U 类型的值安全地转成 T 类型。
             * 比如 U=int, T=double: static_cast<double>(5) → 5.0
             * 比 C 风格的 (T) 更安全，编译器会检查转换是否合法。
             */
            bands_[i] = static_cast<T>(other[i]);
        }
    }

    /* ─────────────────────────────────────────────
     * 二、基本访问方法
     * ───────────────────────────────────────────── */

    /*
     * 获取波段数量
     *
     * 【const 成员函数】
     * int getBandCount() const
     *                    ↑
     *                    +-- 这个 const 修饰的是"隐式的 this 指针"，
     *                        意思是："这个函数不会修改自己的成员变量"。
     *                        这样 const Pixel<T> 对象也能调用此函数。
     *
     * 如果没写 const，则 const Pixel<int> p; p.getBandCount();
     * 会编译报错，因为编译器不确定这个函数会不会偷偷修改 p。
     */
    int getBandCount() const { return static_cast<int>(bands_.size()); }

    /*
     * 获取某个波段的值（可修改版本）
     *
     * 【返回引用 & 的含义】
     * T& 返回的不是值的拷贝，而是值的"别名"（直接指向内存中的原值）。
     * 所以调用者可以这样写：
     *   pixel.band(0) = 100;  // 直接修改了 pixel 内部第0波段的值
     *
     * 如果不返回引用而是返回值：T band(int i) { return bands_[i]; }
     * 则 pixel.band(0) = 100; 只会修改临时拷贝，原值不变——这是个常见陷阱。
     *
     * 【边界检查与异常处理】
     * at(i) 和 [i] 的区别：
     *   - bands_[i]：不检查边界，越界时行为未定义（可能崩溃、可能不崩）
     *   - bands_.at(i)：越界时抛出 std::out_of_range 异常
     * 这里用 at(i) 是为了"防御性编程"——宁可现在崩溃报错，
     * 也不要悄无声息地内存越界，留下以后难以排查的隐患。
     */
    T& band(int index) {
        if (index < 0 || index >= static_cast<int>(bands_.size())) {
            throw std::out_of_range("Pixel::band() - 波段索引越界！"
                " 请求索引=" + std::to_string(index) +
                " 但波段总数=" + std::to_string(bands_.size()));
        }
        return bands_[index];
    }

    /*
     * 获取某个波段的值（只读版本）
     * 给 const Pixel<T> 对象用的，返回的是 const 引用，不能修改。
     *
     * 【函数重载】
     * 两个 band() 函数，参数相同，只有 const 修饰符不同——这叫
     * "const 重载"。编译器会根据调用对象是否是 const 来自动选择。
     */
    const T& band(int index) const {
        if (index < 0 || index >= static_cast<int>(bands_.size())) {
            throw std::out_of_range("Pixel::band() const - 波段索引越界！");
        }
        return bands_[index];
    }

    /*
     * 设置某个波段的值
     */
    void setBand(int index, const T& value) {
        if (index < 0 || index >= static_cast<int>(bands_.size())) {
            throw std::out_of_range("Pixel::setBand() - 波段索引越界！");
        }
        bands_[index] = value;
    }

    /* ─────────────────────────────────────────────
     * 三、运算符重载 —— 让 Pixel 像普通数字一样运算
     *
     * 【大白话理解运算符重载】
     * C++ 允许你给已有的运算符（+、-、*、/、[] 等）赋予"新含义"，
     * 让它们在操作自定义类型时也能正常工作。比如：
     *   pixel_a + pixel_b  // 两个像素"相加"——逐波段相加
     * 如果没有运算符重载，你得写成：
     *   pixel_a.add(pixel_b)  // 啰嗦
     *
     * 【设计原则】
     * 所有算术运算符（+ - * /）都：
     *   1. 不修改自己的值 → 加 const 修饰符
     *   2. 返回新的 Pixel 对象 → 像普通的数字加法一样
     *   3. 逐波段运算 → 两个像素的波段数必须相同，否则抛异常
     * ───────────────────────────────────────────── */

    /*
     * 3.1 operator+ 加法运算符
     *
     * 【语法完整拆解】
     * Pixel operator+(const Pixel& other) const
     *  ↑              ↑        ↑         ↑
     *  |              |        |         +-- 第2个 const：承诺不修改自己
     *  |              |        +-- other 是"另一个像素"的常量引用
     *  |              +-- 运算符函数名：operator 后面跟要重载的符号
     *  +-- 返回值类型：返回一个全新的 Pixel（值返回，不是引用）
     *
     * 为什么返回值不是引用 Pixel& ？
     *   因为返回的是函数内部创建的局部变量 result，函数结束后它就会销毁。
     *   如果返回引用，引用指向的对象已经不存在了，这就是"悬空引用"
     *   （Dangling Reference）——和野指针一样危险。
     *   返回值（非引用）会触发"拷贝/移动"，把局部变量安全地"搬"出去。
     */
    Pixel operator+(const Pixel& other) const {
        // 防御性检查：波段数必须一致，否则运算无意义
        if (bands_.size() != other.bands_.size()) {
            throw std::invalid_argument(
                "Pixel::operator+ 错误：两个像素的波段数不一致！"
                " 左波段数=" + std::to_string(bands_.size()) +
                " 右波段数=" + std::to_string(other.bands_.size()));
        }
        Pixel result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            result.bands_[i] = bands_[i] + other.bands_[i];
        }
        return result;  // 返回局部变量，触发拷贝/移动
    }

    /*
     * 3.2 operator- 减法运算符
     * 逐波段相减，其余逻辑与加法相同
     */
    Pixel operator-(const Pixel& other) const {
        if (bands_.size() != other.bands_.size()) {
            throw std::invalid_argument(
                "Pixel::operator- 错误：两个像素的波段数不一致！");
        }
        Pixel result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            result.bands_[i] = bands_[i] - other.bands_[i];
        }
        return result;
    }

    /*
     * 3.3 operator* 乘法运算符
     * 逐波段相乘
     */
    Pixel operator*(const Pixel& other) const {
        if (bands_.size() != other.bands_.size()) {
            throw std::invalid_argument(
                "Pixel::operator* 错误：两个像素的波段数不一致！");
        }
        Pixel result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            result.bands_[i] = bands_[i] * other.bands_[i];
        }
        return result;
    }

    /*
     * 3.4 operator/ 除法运算符
     * 逐波段相除
     *
     * ⚠️ 【除零检查——防御性编程】
     * 遥感数据中经常出现零值（如水体在红外波段的反射率为0），
     * 如果直接除零，程序会崩溃或产生 inf/nan。
     * 这里做一个安全检查：如果除数为零，抛出异常而不是让程序悄无声息出错。
     */
    Pixel operator/(const Pixel& other) const {
        if (bands_.size() != other.bands_.size()) {
            throw std::invalid_argument(
                "Pixel::operator/ 错误：两个像素的波段数不一致！");
        }
        Pixel result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            if (other.bands_[i] == T(0)) {
                throw std::runtime_error(
                    "Pixel::operator/ 错误：第" + std::to_string(i) +
                    "波段除数为零！遥感数据中的零值需要特殊处理。");
            }
            result.bands_[i] = bands_[i] / other.bands_[i];
        }
        return result;
    }

    /*
     * 3.5 标量运算符 —— 所有波段同时加减乘除一个常数
     */

    Pixel operator+(const T& scalar) const {
        Pixel result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            result.bands_[i] = bands_[i] + scalar;
        }
        return result;
    }

    Pixel operator-(const T& scalar) const {
        Pixel result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            result.bands_[i] = bands_[i] - scalar;
        }
        return result;
    }

    Pixel operator*(const T& scalar) const {
        Pixel result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            result.bands_[i] = bands_[i] * scalar;
        }
        return result;
    }

    Pixel operator/(const T& scalar) const {
        if (scalar == T(0)) {
            throw std::runtime_error("Pixel::operator/(scalar) 错误：标量除数为零！");
        }
        Pixel result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            result.bands_[i] = bands_[i] / scalar;
        }
        return result;
    }

    /*
     * 3.6 复合赋值运算符（+=、-=、*=、/=）
     *
     * 【为什么返回 Pixel&（自身引用）？】
     * 为了支持"链式调用"：p1 += p2 += p3;
     * 返回 *this（自身的引用）是 C++ 中的惯例。
     *
     * 【为什么要修改自己？】
     * 复合赋值的语义就是"在原有的基础上修改"，所以不创建新对象。
     */
    Pixel& operator+=(const Pixel& other) {
        if (bands_.size() != other.bands_.size()) {
            throw std::invalid_argument("Pixel::operator+= 波段数不一致！");
        }
        for (size_t i = 0; i < bands_.size(); ++i) {
            bands_[i] += other.bands_[i];
        }
        return *this;  // 返回自己的引用
    }

    Pixel& operator-=(const Pixel& other) {
        if (bands_.size() != other.bands_.size()) {
            throw std::invalid_argument("Pixel::operator-= 波段数不一致！");
        }
        for (size_t i = 0; i < bands_.size(); ++i) {
            bands_[i] -= other.bands_[i];
        }
        return *this;
    }

    Pixel& operator*=(const Pixel& other) {
        if (bands_.size() != other.bands_.size()) {
            throw std::invalid_argument("Pixel::operator*= 波段数不一致！");
        }
        for (size_t i = 0; i < bands_.size(); ++i) {
            bands_[i] *= other.bands_[i];
        }
        return *this;
    }

    Pixel& operator/=(const Pixel& other) {
        if (bands_.size() != other.bands_.size()) {
            throw std::invalid_argument("Pixel::operator/= 波段数不一致！");
        }
        for (size_t i = 0; i < bands_.size(); ++i) {
            if (other.bands_[i] == T(0)) {
                throw std::runtime_error("Pixel::operator/= 除数为零！");
            }
            bands_[i] /= other.bands_[i];
        }
        return *this;
    }

    /*
     * 3.6b 标量复合赋值运算符（+=、-=、*=、/= 对标量）
     * 所有波段同时加/减/乘/除一个常数
     */
    Pixel& operator+=(const T& scalar) {
        for (size_t i = 0; i < bands_.size(); ++i) {
            bands_[i] += scalar;
        }
        return *this;
    }

    Pixel& operator-=(const T& scalar) {
        for (size_t i = 0; i < bands_.size(); ++i) {
            bands_[i] -= scalar;
        }
        return *this;
    }

    Pixel& operator*=(const T& scalar) {
        for (size_t i = 0; i < bands_.size(); ++i) {
            bands_[i] *= scalar;
        }
        return *this;
    }

    Pixel& operator/=(const T& scalar) {
        if (scalar == T(0)) {
            throw std::runtime_error("Pixel::operator/=(scalar) 错误：标量除数为零！");
        }
        for (size_t i = 0; i < bands_.size(); ++i) {
            bands_[i] /= scalar;
        }
        return *this;
    }

    /*
     * 3.7 下标运算符 [] —— 像数组一样访问波段
     *
     * 【两个版本的 const 重载】
     * - 非 const 版本：返回 T&，可读写
     * - const 版本：返回 const T&，只读
     *
     * 这样设计的原因是：
     *   Pixel<int> p(3);
     *   p[0] = 255;          // 调用非const版本，可以赋值
     *   const Pixel<int>& r = p;
     *   int v = r[0];        // 调用const版本，只能读取
     *   // r[0] = 255;       // 编译错误！const引用不能修改
     */
    T& operator[](int index) { return band(index); }
    const T& operator[](int index) const { return band(index); }

    /*
     * 3.8 比较运算符
     * 逐个波段比较，类似于字符串的字典序比较
     */

    bool operator==(const Pixel& other) const {
        if (bands_.size() != other.bands_.size()) return false;
        for (size_t i = 0; i < bands_.size(); ++i) {
            if (bands_[i] != other.bands_[i]) return false;
        }
        return true;
    }

    bool operator!=(const Pixel& other) const {
        return !(*this == other);  // 利用 == 实现 !=，减少重复代码
    }

    /*
     * 小于运算符：用于 std::map 的键、std::set 的排序等
     * 比较规则：从第0波段开始逐个比较，第一个不同的波段决定大小
     */
    bool operator<(const Pixel& other) const {
        size_t minSize = (bands_.size() < other.bands_.size())
                         ? bands_.size() : other.bands_.size();
        for (size_t i = 0; i < minSize; ++i) {
            if (bands_[i] < other.bands_[i]) return true;
            if (bands_[i] > other.bands_[i]) return false;
        }
        // 所有共同波段都相等时，波段数少的算"小"
        return bands_.size() < other.bands_.size();
    }

    bool operator>(const Pixel& other) const { return other < *this; }
    bool operator<=(const Pixel& other) const { return !(other < *this); }
    bool operator>=(const Pixel& other) const { return !(*this < other); }

    /*
     * 3.9 类型转换运算符
     *
     * 【语法拆解】
     * template <typename U>
     * operator Pixel<U>() const
     *   ↑
     *   +-- operator + 类型名：定义了"如何把自己变成另一个类型"
     *
     * 使用场景：
     *   Pixel<int> pi(3); pi[0]=100;
     *   Pixel<double> pd = static_cast<Pixel<double>>(pi); // 显式转换
     *   或者：
     *   Pixel<double> pd = pi.convertTo<double>(); // 如果不定义此运算符
     *
     * ⚠️ 这里故意没加 explicit，因为有时确实希望隐式转换。
     *    但为了安全，用 static_cast 显式调用更推荐。
     */
    template <typename U>
    operator Pixel<U>() const {
        Pixel<U> result(static_cast<int>(bands_.size()));
        for (size_t i = 0; i < bands_.size(); ++i) {
            result[i] = static_cast<U>(bands_[i]);
        }
        return result;
    }

    /*
     * 3.10 流输出运算符 <<
     *
     * 【语法拆解 —— 为什么写在类外面？】
     * friend std::ostream& operator<<(std::ostream& os, const Pixel<T>& p)
     *   ↑                    ↑
     *   |                    +-- 第一个参数是 ostream&，不是 Pixel
     *   +-- friend 关键字：声明这个"外部函数"是这个类的"朋友"
     *
     * 为什么 operator<< 必须是友元函数而不是成员函数？
     * 因为调用语法是：cout << pixel  // cout 在 << 的左边
     * 如果 operator<< 是成员函数，则必须写成 pixel << cout，这很奇怪。
     * 作为非成员函数，ostream 可以是第一个参数。
     * friend 让这个外部函数可以访问 Pixel 的私有成员 bands_。
     */
    friend std::ostream& operator<<(std::ostream& os, const Pixel<T>& p) {
        os << "Pixel(bands=" << p.bands_.size() << ", values=[";
        for (size_t i = 0; i < p.bands_.size(); ++i) {
            if (i > 0) os << ", ";
            os << p.bands_[i];
        }
        os << "])";
        return os;
    }

    /*
     * 获取内部 vector 的只读引用
     * 用于需要直接访问波段数组的高效操作
     */
    const std::vector<T>& getBands() const { return bands_; }
};

/*
 * 全局标量运算符 —— 支持 scalar + pixel 的写法
 *
 * 比如：Pixel<int> p(3); p[0]=10;
 *       auto r = 5 + p;  // 5 是 int，需要 + 左边是 int 的版本
 *
 * 这个函数让"标量 + 像素"也能正常工作
 */
template <typename T>
Pixel<T> operator+(const T& scalar, const Pixel<T>& pixel) {
    return pixel + scalar;  // 复用 Pixel 内部的 operator+(scalar)
}

template <typename T>
Pixel<T> operator-(const T& scalar, const Pixel<T>& pixel) {
    Pixel<T> result(pixel.getBandCount());
    for (int i = 0; i < pixel.getBandCount(); ++i) {
        result[i] = scalar - pixel[i];
    }
    return result;
}

template <typename T>
Pixel<T> operator*(const T& scalar, const Pixel<T>& pixel) {
    return pixel * scalar;  // 复用已有的 operator*(scalar)
}

template <typename T>
Pixel<T> operator/(const T& scalar, const Pixel<T>& pixel) {
    Pixel<T> result(pixel.getBandCount());
    for (int i = 0; i < pixel.getBandCount(); ++i) {
        if (pixel[i] == T(0)) {
            throw std::runtime_error("operator/(scalar, pixel) 除数为零！");
        }
        result[i] = scalar / pixel[i];
    }
    return result;
}

#endif  // PIXEL_H
