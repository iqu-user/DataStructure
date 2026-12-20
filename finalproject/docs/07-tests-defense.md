# 第 7 步：最终测试、项目报告与答辩准备

- 日期：2026-12-20
- 状态：测试通过、项目报告已生成、答辩提纲已完成

> 第 8 步新增了 Windows 原生桌面界面（`course_system_gui.exe`，见
> [08-desktop-gui.md](08-desktop-gui.md)）。桌面界面的实测记录在 08 文档中；下面保留
> 控制台版和后端测试的说明。

## 1. 测试环境

- Windows 64 位
- GCC，`-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror`
- 所有测试都在项目根目录 `finalproject/` 下运行，程序默认读取 `data/`
- 测试只修改临时目录或 `$env:TEMP` 下的数据副本，不修改仓库中的 `data/`

## 2. 自动测试

### 2.1 编译运行完整程序

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
.\course_system.exe
```

或：

```powershell
$src = Get-ChildItem .\src\*.c | ForEach-Object { $_.FullName }
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc @src -o course_system.exe
```

### 2.2 哈希表测试

```powershell
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc `
  src\hash_util.c src\student.c src\course.c tests\test_hash_table.c -o hash_test.exe
.\hash_test.exe
```

预期：

```text
PASS hash_util
PASS invalid_arguments
PASS student_table
PASS course_table
ALL HASH TABLE TESTS PASSED
```

### 2.3 文件 I/O 测试

```powershell
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc `
  src\hash_util.c src\student.c src\course.c src\codeset.c src\waitlist.c `
  src\offering.c src\selection.c src\app.c src\csv.c src\fileio.c `
  tests\test_fileio.c -o fileio_test.exe
.\fileio_test.exe
```

预期：

```text
PASS csv_split
PASS load_dataset
PASS roundtrip
PASS missing_directory
ALL FILE IO TESTS PASSED
```

当前报告：3 条规则1冲突、其他警告 0 条；六个文件的保存后内容与原文件一致。

### 2.4 业务测试

```powershell
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc `
  src\hash_util.c src\student.c src\course.c src\codeset.c src\waitlist.c `
  src\offering.c src\selection.c src\app.c src\csv.c src\fileio.c `
  src\catalog.c src\enrollment.c tests\test_business.c -o business_test.exe
.\business_test.exe
```

预期：

```text
PASS catalog_management
PASS course_modification_rules
PASS enrollment_rules
PASS offering_management
PASS waitlist_fifo
PASS waitlist_switch_section
ALL BUSINESS TESTS PASSED
```

### 2.5 查询推荐测试

```powershell
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc `
  src\hash_util.c src\student.c src\course.c src\codeset.c src\waitlist.c `
  src\offering.c src\selection.c src\app.c src\csv.c src\fileio.c src\query.c `
  tests\test_query.c -o query_test.exe
.\query_test.exe
```

预期：

```text
PASS query_recommendation
ALL QUERY TESTS PASSED
```

## 3. 测试覆盖

| 模块 | 覆盖内容 | 结果 |
| --- | --- | --- |
| 哈希表 | djb2、链地址法、装载因子、扩容、重复键、删除、空参数 | 通过 |
| CSV/文件 | BOM、引号、转义、空行、非法引号、缺失目录、六文件往返 | 通过 |
| 启动校验 | 学生/课程/开课/选课/候补数量、缓存重算、3条规则1冲突 | 通过 |
| 基础管理 | 学生/课程增删改、删除保护、课程学分与先修修改规则 | 通过 |
| 选课 | 当前学期、同课程、先修、时间、学分、满员入候补 | 通过 |
| 候补 | FIFO、编号、学分/课表开销、递补、自动转班、阻塞标记 | 通过 |
| 开课管理 | 新增、修改容量/时间/教师、时间冲突、同步课表、删除保护 | 通过 |
| 查询推荐 | 课表格式、推荐条件（已修/已选/满员/冲突/学分上限） | 通过 |
| 菜单 | 学生新增、开课新增、选课→候补→退课递补、转班、查询、退出保存 | 脚本化冒烟通过 |

## 4. 已发现并修复的问题

1. 最初满员只返回 `ENROLL_FULL`，没有候选记录；第 5 步改为创建候补记录并入队。
2. 原始数据把“已选上 + 同课程另一教学班候补”也当作冲突；按常识解释为转班申请后，冲突数从 12 降为 3，候补递补成功时自动退出原教学班。
3. 开课时间修改如果不更新课表，会造成实际冲突；已在 `catalog_offering_update` 中先校验所有当前已选学生、再同步课表。
4. 输入结束后未保存修改会丢失；菜单在正常退出时提示保存，脚本测试也覆盖了保存后重新读取 CSV。

## 5. 演示流程（建议 3～5 分钟）

1. 启动 `.\course_system.exe`，指出学生 50、课程 14、开课 29、候补 11，以及 3 条规则1警告；
2. 查询与推荐 → 输入 2025210002 → 打印课表和学分；
3. 推荐可选课程，说明推荐排除了已修、已选、满员、冲突和超额教学班；
4. 选课与退课 → 退掉 K006 的 2025210001 → 说明队首 2025210002 从 K005 自动转班到 K006；
5. 说明原始数据 3 条双教学班冲突保留警告，不擅自删除；
6. 展示保存数据/退出保存，说明 CSV 六个文件与配置；
7. 最后指出主要数据结构：链地址法哈希表、选课记录链表、链式 FIFO 候补队列、7×12 课表。

## 6. 答辩可能问题与参考回答

### Q1：为什么用链地址法哈希表，而不是数组线性查找？

学生和课程按主键频繁查找、插入、删除。哈希表平均查找/插入为 O(1)。链地址法用链表处理冲突，结构简单，删除节点不需要墓碑标记。装载因子超过 0.75 时自动扩到下一个素数容量并重新挂链。学生表初始 97 桶，课程表 23 桶；哈希函数使用 djb2。冲突严重时最坏退化为 O(n)。

### Q2：候补为什么用链式队列？FIFO 怎么保证？

每个开课记录挂一个 `WaitQueue`，包含 `head`、`tail`、`count`。入队在 tail，O(1)；递补在 head，O(1)。原始数据中 K006 等有 6 个候补，W1～W6 严格按入队顺序出队。候补记录编号 `H###` 与选课记录编号 `X####` 分开维护，避免编号混用。

### Q3：如何保证同一学生同一课程不会有两个教学班？

直接选课时检查学生当前学期的选课记录：如果已有同课程记录就返回 `ENROLL_SAME_COURSE`。若教学班已满，允许已选同课程另一教学班的学生把该次候补视作转班申请；递补成功时在 `promote_waitlisted` 中先删除原“已选上”记录、扣回原学分和课表、减少原教学班人数，再把候补记录改为“已选上”。最终始终只有一条已选上记录。原始数据中的 9 条候补转班记录因此不再计为冲突。

### Q4：退课后怎样自动递补？递补前校验什么？

`enrollment_drop` 删除已选记录、扣学分、清课表、减少已选人数后调用 `promote_waitlisted`。只要还有空位且队列非空，就查看队首：重新检查所属对象、当前学期、没有其他同课程候补、同课程“已选上”不超过一条、先修完整、无时间冲突、学分上限。合格则出队、转正并更新数据；若队首不合格，`head_blocked=1`，队列保持不变，不删除记录。

### Q5：为什么只报告 3 条冲突，不自动清理？

原始数据中 2026210002、2026210006、2026210010 同时拥有 C003 的 K003、K004 两条已选上记录。删除哪一条都会影响成绩、学分或选课意愿，系统不能静默替学生做决定，因此只在校验报告里指出，保留原始备份。候补转班不是冲突，因为候补期间学生只有一条已选上记录，转正时会自动退掉原教学班。

### Q6：修改课程学分或先修条件会影响历史成绩吗？

不会。`Selection.grade`、`earned_credits` 与 `Student.earned_credits` 不回算。修改学分时只重新计算当前学期已在修课程的 `Student.current_credits` 缓存（按最新学分）；历史成绩和已获得学分保持不变。修改先修条件只影响之后的新选课资格，已有选课记录不会因此被删除或取消。

### Q7：时间冲突怎么检测？复杂度怎么样？

`Student.timetable[7][12]` 是 7 天、每天 12 节的二级指针数组，元素指向已选 `Offering`。选课或修改开课时间时只检查新教学班 start_period 到 end_period 的若干格，每格是否已有别的开课记录。单个教学班节次不超过 12，所以一次时间冲突检查至多 O(12)，相当于 O(1)。合法修改时间会同步清理旧格并写入新格。

### Q8：删除学生、课程、开课记录时如何保证没有悬空引用？

业务层先检查关联数据：

- 学生有选课记录 → 禁止删除；
- 课程有开课记录，或被其它课程作为先修引用的记录，或出现在学生已修集合 → 禁止删除；
- 开课记录有选课或候补记录 → 禁止删除。

通过检查才从哈希表/链表摘除并释放。`Student.timetable`、`Selection.offering`、`WaitNode.selection` 都只是引用，由 `app_destroy` 按“开课记录及候补队列 → 学生选课记录 → 学生/课程哈希表”的顺序统一释放。

### Q9：系统如何保存和保证文件读回一致？

`fileio_save_all` 按固定顺序写入 `config.txt`、`students.csv`、`courses.csv`、`offerings.csv`、`selections.csv`、`waitlist.csv`。加载时先读入记录，再重建哈希表、课表、候补队列、学生学分和开课已选人数，并将缓存与文件值比较。原始数据的六文件往返测试保存后逐字节一致；新增加选择后也会写回新缓存。

### Q10：菜单层如何避免错误输入和未保存丢失？

菜单序号用 `strtol` 检查，整数字段检查范围，字符串检查长度；修改时可回车保持原值，新增/必填项回车取消。所有修改先只在内存生效，退出时若有 `dirty` 标记就询问保存。手动“保存数据”调用 `fileio_save_all`。输入 EOF 结束时会丢弃未保存的修改。

### Q11：查询推荐与选课校验有什么不同？

推荐是给学生的建议列表，因此除了直接选课资格外，还排除了已经修过的课程；而且只推荐有空位的教学班。满员教学班仍然可以手动选课进入候补。

### Q12：项目的复杂度、可改进之处？

- 哈希表平均 O(1)；
- 选课资格检查 O(选课记录数 + 先修数 + 节次数)，学生个人记录通常很小；
- 候补入队/队首递补 O(1)，自动转班还要扫描学生的选课记录并更新原教学班；
- 推荐遍历全部开课记录，若有 m 个开课记录则为 O(m × (个人记录数 + 节次数))。

后续可增加候补取消、扩容后自动递补、重复冲突清理工具、撤销/重做、菜单分页和自动化 UI 测试。项目当前是单进程桌面/控制台程序，不涉及并发和事务。

## 7. 交付物

- [课程设计报告（Word）](course-project-report.docx)
- [课程设计报告（PDF）](course-project-report.pdf)
- [报告 Markdown 源稿](course-project-report.md)
- [项目 README](../README.md)
- [分步实现文档索引](README.md)
- 代码：`../src/`
- 测试：`../tests/`
