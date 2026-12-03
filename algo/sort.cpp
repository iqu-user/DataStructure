/* //自定义sort

//常见的3种用法
//1.普通函数
#include <algorithm>
bool cmp(int a, int b) {
    return a > b;          // a 比 b 大 → a 排前面 → 降序
}

sort(v.begin(), v.end(), cmp);   // 传函数名，不要写 cmp()



//2.lambda
sort(v.begin(), v.end(), [](int a, int b) {
    return a > b;
});


[](int a, int b) { return a > b; }
// ↑捕获列表  ↑参数      ↑返回类型自动推导 + 函数体
// [] 是捕获列表，用来"带进"外部变量，比如 [&] 按引用捕获，[n] 按值捕获 n；
// 参数类型可以写 const T& 避免拷贝，也可以写 auto（C++14，泛型 lambda）：



sort(v.begin(), v.end(), [](const auto& a, const auto& b) {
    return a > b;
});//常用//


//3.仿函数（函数对象，结构体 + operator()）
struct Cmp {
    bool operator()(const Student& a, const Student& b) const {
        return a.total > b.total;
    }
};

sort(v.begin(), v.end(), Cmp());   // 注意要构造一个对象，带 ()


//注意：比较器必须满足严格弱序，return后面不能有等于号

//降序用现成的greater
sort(v.begin(), v.end(), greater<int>());       // int 降序
sort(v.begin(), v.end(), greater<>());          // C++14 起可省模板参数
sort(v.begin(), v.end(), less<int>());          // 等价于默认升序

//pair默认就是字典序，可以直接排
vector<pair<int,int>> p = {{2,1},{1,9},{1,3}};
sort(p.begin(), p.end());        // 先按 first 升序，first 相同按 second 升序
sort(p.rbegin(), p.rend());      // 反着来：整体降序 */