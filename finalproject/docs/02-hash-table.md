# 第 2 步：C 语言链地址法哈希表

- 日期：2026-12-15
- 语言：C11
- 状态：已完成并通过单元测试
- 相关规则：[business-rules.md](business-rules.md)

对应代码：

- 公共工具：`src/hash_util.h`、`src/hash_util.c`
- 学生表：`src/student.h`、`src/student.c`
- 课程表：`src/course.h`、`src/course.c`
- 单元测试：`tests/test_hash_table.c`
- 核心类型：`src/types.h`

---

## 1. 为什么用链地址法

前一步已经分析过：参考代码使用的是开放定址法中的线性探测，它本身是合法的哈希表实现，
但我们的系统有几个特点：

1. 主键是字符串，需要先计算字符串哈希值。
2. 学生会增删改，课程也会增删改，删除操作较多。开放定址法需要墓碑，
   墓碑积累会影响后续查找和插入。
3. 链地址法删除节点时直接摘链，不需要墓碑；扩容时也只需要重新挂链。

最终采用：

```text
桶下标 = hash_string(key) % 桶数量
冲突处理 = 每个桶挂一条单向链表
```

学生节点通过 `Student.hash_next` 串链，课程节点通过 `Course.hash_next` 串链。

## 2. 字符串哈希与素数容量

`src/hash_util.c` 中：

- 使用 djb2 字符串哈希函数：

```text
h = 5381
for each character c:
    h = h * 33 + (unsigned char)c
```

- 再对桶数量取余，得到桶下标。
- 使用递增素数表作为桶数量，当前表为：

```text
23, 47, 97, 197, 397, 797, 1597, 3203, 6421,
12853, 25717, 51437, 102877, 205759, 411527, 823117, 1646237
```

- 初始容量：
  - 学生表：97
  - 课程表：23
- 装载因子上限：0.75。
- 每次插入前检查 `(size + 1) / capacity` 是否超过上限；超过则先扩容，再插入。

初始容量和素数表都预留了增长空间；超过当前表最后一个素数时，扩容返回失败，
不会发生越界。

## 3. 接口与所有权

学生表和课程表使用同一套操作思路：

```c
TableResult student_table_init(StudentTable *table);
void        student_table_destroy(StudentTable *table);
Student    *student_table_find(const StudentTable *table, const char *id);
TableResult student_table_insert(StudentTable *table, Student *student);
Student    *student_table_remove(StudentTable *table, const char *id);
```

课程表对应为：

```c
TableResult course_table_init(CourseTable *table);
void        course_table_destroy(CourseTable *table);
Course     *course_table_find(const CourseTable *table, const char *code);
TableResult course_table_insert(CourseTable *table, Course *course);
Course     *course_table_remove(CourseTable *table, const char *code);
```

返回码：

| 返回值 | 含义 |
|---|---|
| `TABLE_OK` | 操作成功 |
| `TABLE_DUPLICATE` | 主键已存在，插入被拒绝 |
| `TABLE_NOMEM` | 扩容时内存分配失败或容量已到上限 |
| `TABLE_INVALID` | 参数无效，或表未初始化 |

所有权约定：

- 插入成功：表接管节点内存。
- 插入失败（例如重复主键）：节点仍归调用者，需要由调用者释放。
- 删除成功：返回被摘下的节点，由调用者负责释放。
- 销毁表：释放桶数组和表中剩余节点。
- 当前还没有接入选课记录；后续接入 `Student.selections` 后，销毁表时要同步处理选课记录链表的清理。

## 4. 关键实现细节

### 4.1 插入

插入顺序：

1. 检查参数和空主键。
2. 先用主键查找，避免重复插入。
3. 检查装载因子，必要时扩容。
4. 将节点挂到目标桶的链表头部。
5. `size++`。

先查重再扩容，可以避免重复键插入失败时做了一次无意义的扩容。

### 4.2 扩容

扩容函数为 `student_table_rehash` / `course_table_rehash`：

1. `calloc` 新的桶数组。
2. 遍历旧桶的所有节点，用新容量重新计算桶下标。
3. 把节点重新挂到新桶链上。
4. 释放旧桶数组，更新容量。

只移动桶数组，不移动 `Student`/`Course` 节点本身。因此：

- `Offering.course` 指向的 `Course *` 仍然有效；
- `Selection.student` 指向的 `Student *` 仍然有效；
- 这也是链地址法节点要放在堆上的原因。

### 4.3 删除

删除时沿着桶链找到节点，修改前一个指针或桶头，把节点摘下来，并清空它的
`hash_next`，最后减少 `size`。

链地址法删除不需要 `STATE_USING`、`STATE_DEL` 这类墓碑状态。
这一点和参考代码的线性探测实现不同。

### 4.4 模块边界

- 哈希表只保证**主键唯一**：学生学号唯一、课程号唯一。
- “同一学生同一学期同一课程只能有一个教学班”是业务规则，
  由后面的选课模块检查，不放进哈希表。
- 哈希表只负责存储和检索，不负责检查学生是否已有选课记录、课程是否有关联开课记录等业务关系。

## 5. 单元测试

测试文件：`tests/test_hash_table.c`

编译命令：

```text
gcc -std=c11 -Wall -Wextra -Wpedantic -Isrc src/hash_util.c src/student.c src/course.c tests/test_hash_table.c -o tests/test_hash_table.exe
```

运行结果：

```text
PASS hash_util
PASS invalid_arguments
student table: 300 records, final capacity 797
PASS student_table
course table: 80 records, final capacity 197
PASS course_table
ALL HASH TABLE TESTS PASSED
```

测试覆盖：

- djb2 哈希函数的稳定性和基本性质；
- 下一个素数容量的选择；
- 未初始化表的无效参数处理；
- 学生表 300 条记录：插入、按学号查找、重复键拒绝、删除、重新插入、
  多次扩容和全部重新查找；
- 课程表 80 条记录：同样覆盖插入、查找、重复键、删除、重新插入和扩容；
- 销毁后桶数组指针、容量、元素个数清零，且可以重复销毁；
- 删除节点和销毁表时释放动态内存。

另外用 `-Werror`（把警告当错误）重新编译并运行，仍然全部通过。

说明：本机 MinGW GCC 8.1 没有提供 `libasan`，AddressSanitizer 无法链接；
这并不表示代码有 AddressSanitizer 报错。当前已通过 `-Werror` 编译和完整的
分配/释放路径测试验证。

## 6. 下一步

下一步实现 CSV 读取、保存和启动校验：

- 从 `data/` 加载学生、课程、开课记录；
- 用本步的哈希表按学号/课程号建立索引；
- 读取选课记录和候补表后，建立学生个人选课链表和课表缓存；
- 校验原始数据中的冗余字段，并报告与业务规则冲突的记录。

> 第 3 步已经完成：CSV 导入导出、统一配置和启动校验的说明见
> [03-csv-io.md](03-csv-io.md)。
