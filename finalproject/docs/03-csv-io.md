# 第 3 步：CSV 导入导出与启动校验

- 日期：2026-12-20
- 语言：C11
- 状态：已完成并通过测试
- 相关规则：[business-rules.md](business-rules.md)

## 1. 本步新增的模块

| 文件 | 职责 |
|---|---|
| `src/csv.h/.c` | 拆分一行 CSV、保留空字段、处理双引号字段和转义；按需给输出字段加引号 |
| `src/codeset.h/.c` | 课程编号集合：清空、加入、包含判断、集合比较、转成字符串 |
| `src/offering.h/.c` | 开课记录单向链表：查找、追加、计数、释放 |
| `src/selection.h/.c` | 学生个人选课记录链表：追加、释放、按开课记录查找 |
| `src/waitlist.h/.c` | FIFO 候补队列：建队、入队、出队、查看队首、检测是否已在队中 |
| `src/app.h/.c` | `AppState` 统一状态：两张哈希表、开课记录链表、当前学期、下一流水号；统一初始化与释放 |
| `src/fileio.h/.c` | 五个 CSV 的读取、保存和启动校验 |
| `data/config.txt` | 当前学期配置，初始值为 `current_term=2026-2027-1` |
| `tests/test_fileio.c` | CSV 解析、加载、保存往返、错误路径测试 |

第 2 步的学生/课程哈希表也补了 `for_each` 遍历接口，用于数据收集、保存和统一清理。

## 2. 加载顺序

`fileio_load_all` 的加载顺序是：

```text
config.txt
  ↓
courses.csv（先有课程，学生已修课程和开课记录才能校验）
  ↓
students.csv
  ↓
offerings.csv（开课记录指向课程）
  ↓
selections.csv（选课记录指向学生和开课记录）
  ↓
waitlist.csv（候补记录需要找到“候补中”的选课记录）
  ↓
校验 + 重算
```

之所以这样排序，是为了让每条记录在被引用之前已经存在：

- 学生记录中的已修课程要能在课程表中找到；
- 开课记录要能找到对应课程；
- 选课记录要能找到学生和开课记录；
- 候补记录要能找到对应学生、开课记录，以及状态为“候补中”的选课记录。

## 3. AppState 与当前学期

`AppState` 集中保存：

```text
students / courses        两张哈希表
offerings                 开课记录链表
current_term              从 config.txt 读取
next_selection_no         下一选课流水号
next_waitlist_no          下一候补流水号
```

当前学期不再由各个业务函数自己写死。`config.txt` 的格式是简单的键值：

```text
current_term=2026-2027-1
```

程序启动时读取到 `AppState.current_term`，后续选课、候补递补等函数都从统一状态取得当前学期。

同时，学生和课程哈希表只负责按主键索引，不负责判断“同一学生同一学期同一课程只能有一个教学班”这条业务规则。

## 4. CSV 解析与写出

### 4.1 读取

- 文件以二进制方式读取，避免 Windows 文本模式自动改行尾；
- 自动处理文件开头的 UTF-8 BOM；
- 兼容 CRLF 和 LF 行尾；
- 空字段会被保留，例如“先修课程集合为空”会正确读成空字符串；
- 支持双引号字段、字段内的逗号、以及 `""` 转义；
- 不支持字段内部换行（当前课程数据不需要）；
- 读表头时逐个字段比对，列名或列数不对就拒绝加载；
- 数值、日期时间等字段在对应加载函数中再做格式校验。

### 4.2 写出

- 每个 CSV 写 UTF-8 BOM 和 CRLF，保持与原数据一致；
- 有逗号、双引号、CR/LF 的字段才加双引号；
- 表头固定取自文件内的表头常量；
- 学生按学号排序；
- 课程按课程号排序；
- 开课记录按链表顺序；
- 选课记录按记录编号排序；
- 候补记录按排队编号排序。

## 5. 加载时的结构校验

这些属于会导致加载失败的结构性问题：

- 文件打不开、表头不对、CSV 格式错误、列数不对；
- 主键为空、字段过长、数字字段非法；
- 课程号/学号/开课记录编号/选课记录编号/排队编号重复；
- 先修课程不存在、课程把自身设为先修课程；
- 开课记录引用的课程不存在；
- 选课记录引用的学生或开课记录不存在；
- 候补记录找不到对应的“候补中”选课记录；
- 候补队列编号或选课记录编号不符合 `X`/`H` + 数字的格式；
- 已完成记录缺少成绩或获得学分；非已完成记录却填了成绩或获得学分。

其中“已选人数”“已修学分”等冗余字段不直接作为错误条件：它们会和选课明细重算后的结果比较，不一致就报告并按明细重算。

## 6. 启动校验与重算

校验时按选课明细重算以下内容：

| 字段 | 重算方式 |
|---|---|
| `Student.completed_courses` | 所有状态为“已完成”的选课记录对应的课程号（去重） |
| `Student.earned_credits` | 所有“已完成”记录的 `earned_credits` 之和 |
| `Student.current_credits` | 当前学期状态为“已选上”的课程学分之和 |
| `Student.timetable` | 当前学期“已选上”记录占用的星期/节次 |
| `Offering.enrolled_count` | 该开课记录下状态不是“候补中”的选课记录数 |

重算前的文件值会先保留下来用于比较；如果不同，就输出警告并采用重算后的值。

`ValidationReport` 记录以下统计：

- `rule1_conflicts`：同一学生、同一当前学期、同一课程号出现多条教学班记录时的冲突对数；
- `completed_set_mismatches`：已修课程集合与明细不一致的学生数；
- `credit_mismatches`：学分缓存与明细不一致的学生数；
- `offering_count_mismatches`：已选人数与明细不一致的开课记录数；
- `time_conflicts`：当前学期已选课程时间冲突数；
- `waitlist_mismatches`：候补队列与“候补中”记录不一致的数量；
- `total_warnings`：以上失败项之和。

### 本次数据的结果

加载 `data/` 的结果：

```text
50 名学生，14 门课程，29 条开课记录
405 条选课记录，其中 11 条候补记录
29 个开课记录各有一个 FIFO 候补队列
候补队列结点总数 11
规则1冲突：12 处
其他校验警告：0 条
```

规则 1 的 12 处来自：

- 6 处 C004 冲突：学生已经选中 K005，又候补 K006；
- 3 处 C003 冲突：3 名学生已经同时选中 K003 和 K004；
- 3 处 C003 冲突：学生已经选中 K004，又候补 K003。

程序只报告，不自动删除或修复这些冲突记录。`data/original/` 中的原始数据和规则文档中记录的冲突都保持原样。
后续的新选课、新候补以及候补递补需要按规则 1 继续校验。

## 7. 导出与往返测试

`fileio_save_all` 会写回六个文件：

```text
config.txt
students.csv
courses.csv
offerings.csv
selections.csv
waitlist.csv
```

测试会做两件事：

1. 从 `data/` 加载，保存到临时目录 `tests/_tmp_fileio/`；
2. 将保存出的六个文件与 `data/` 中的原文件逐字节比较，再重新加载一次并验证统计结果仍然一致。

当前结果：六个文件全部逐字节一致，重新加载后的数量、校验报告和关键字段也一致。

## 8. 测试

编译并运行：

```text
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Isrc src/hash_util.c src/student.c src/course.c src/codeset.c src/waitlist.c src/offering.c src/selection.c src/app.c src/csv.c src/fileio.c tests/test_fileio.c -o tests/test_fileio.exe
tests/test_fileio.exe
```

测试覆盖：

- CSV 拆分：BOM、带逗号的引号字段、`""` 转义、空字段、空行、非法引号、缓冲区不足；
- 从 `data/` 加载全部五张表，并检查数量、校验报告、代表性学生/课程/开课记录/候补记录；
- 保存后再加载，并比较六个文件的字节内容；
- 不存在的目录会返回失败；
- 哈希表原有测试和类型编译检查仍通过。

测试输出中的关键部分：

```text
PASS csv_split
...
规则1冲突：学号 2025210002，课程 C004，已选上 K005 与 候补中 K006
...
数据校验完成：规则1冲突 12 处，其他警告 0 条，合计 12 条。
PASS load_dataset
PASS roundtrip
PASS missing_directory
ALL FILE IO TESTS PASSED
```

## 9. 清理和所有权

`app_destroy` 的清理顺序：

1. `offering_list_destroy`：释放所有开课记录，以及每个开课记录的候补队列结点；
2. 遍历学生，释放每个学生的个人选课记录链表；
3. `student_table_destroy`、`course_table_destroy`：释放学生和课程节点。

这里 `WaitNode` 只引用 `Selection`，`Selection` 只引用 `Offering` 和 `Student`，都不负责释放被引用的对象。
所以必须由 `AppState` 统一决定释放顺序，不能单独销毁某个哈希表就完事。

## 10. 当前限制与下一步

当前限制：

- CSV 解析器不支持字段内嵌换行；
- 记录编号使用固定宽度流水号，继续新增记录前要维护 `next_*_no`；
- 现有 12 处规则1冲突只报告不清理；
- 还没有选课/退课、候补递补和课程管理菜单。

下一步进入业务逻辑：

- 按规则 1 校验同课程唯一教学班；
- 检查先修课程、时间冲突、学分上限和容量；
- 候补队列 FIFO 入队、退课触发递补；
- 递补前重新校验资格；
- 再往后做课表打印、学分统计、推荐和多级菜单。

> 第 4 步已经完成基础数据管理和选课/退课（不含候补递补），见
> [04-catalog-enrollment.md](04-catalog-enrollment.md)。
