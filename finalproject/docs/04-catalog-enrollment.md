# 第 4 步：基础数据管理与选课/退课

- 日期：2026-12-20
- 语言：C11
- 状态：已完成并通过测试
- 本步合并范围：基础数据管理 + 选课/退课
- 相关规则：[business-rules.md](business-rules.md)

> 第 5 步更新：满员现在会进入候补并返回 `ENROLL_WAITLISTED`，不再返回
> `ENROLL_FULL`；`enrollment_drop` 增加了候补递补报告参数并会自动递补。
> 下面保留第 4 步当时的实现说明，最新行为见
> [05-waitlist-offering.md](05-waitlist-offering.md)。

## 1. 本步完成的工作

| 文件 | 职责 |
|---|---|
| `src/catalog.h/.c` | 学生、课程的新增、修改、删除以及删除保护 |
| `src/enrollment.h/.c` | 选课、退课及全部资格校验 |
| `src/selection.h/.c` | 补充从学生个人选课链表中摘除一条记录的接口 |
| `tests/test_business.c` | 使用真实数据和可控测试学生验证业务规则 |

以下内容**还没有**在本步实现：

- 容量已满时的候补入队与退课自动递补；
- 学生、课程、开课记录的菜单界面；
- 学生/课程的批量导入菜单（文件读写层已完成）；
- 开课记录的增删改。

因此现在选到已满的教学班会返回 `ENROLL_FULL`，不会自动进候补；退课也不会触发候补递补。

## 2. 基础数据管理

### 2.1 学生

- `catalog_student_add`：新增学生，学号是主键，必须唯一。
- `catalog_student_update`：修改姓名、性别、专业、班级、年级、最大可选学分。
- `catalog_student_delete`：学生存在任意选课记录时禁止删除。

约定：

- 学号不可修改；
- 已修学分、本学期学分、已修课程集合、选课记录、课表都是业务缓存/明细，
  不通过学生修改函数直接改；
- 新增学生从零学分、空选课记录开始；
- 最大可选学分不能小于本学期已选学分，避免直接制造“已选学分超过上限”的状态。

### 2.2 课程

- `catalog_course_add`：新增课程，课程号唯一，先修课程必须是已存在的课程且不能是自身。
- `catalog_course_update`：修改课程名称、类型、学分、开课学期和先修课程。
- `catalog_course_delete`：有关联记录时禁止删除。

课程号是主键，本步不允许修改课程号，避免破坏选课记录、先修关系和集合缓存中的引用。

删除保护检查：

1. 是否存在引用该课程的开课记录；
2. 其他课程是否把它列为先修课程；
3. 是否有学生的已修课程集合中包含它。

第 2、3 项是对业务规则中“不得产生无效关联”的补充保护。若老师只要求检查开课记录，
可以按老师口径调整。

### 2.3 修改课程信息时的历史数据

按确定版规则实现：

- 历史已完成记录的 `grade`、`earned_credits` 不变；
- 学生的 `earned_credits` 和 `completed_courses` 不因课程修改而重新计算；
- 修改先修条件不会让已经选上的记录失效，新先修条件只用于之后的新选课资格检查；
- 课程学分修改时，当前学期仍在修读的选课会按新学分重新计算 `Student.current_credits`，
  但不修改任何历史成绩或已获得学分。

第三种情况是当前实现口径：`current_credits` 是当前学期的学分缓存，不是历史结果；
保持它与课程当前学分一致，后续的学分上限判断和保存/加载校验才不会出现矛盾。

## 3. 选课

入口：

```c
EnrollmentResult enrollment_select(AppState *app,
                                   Student *student,
                                   Offering *offering,
                                   Selection **out_selection);
```

校验顺序：

1. 学生和开课记录都必须是当前 `AppState` 中存在的对象，参数和数据状态有效；
2. 开课记录的学期必须等于 `AppState.current_term`；
3. 同一学生、同一学期、同一课程号只能有一个教学班记录（含候补中记录）；
4. 课程的先修课程必须都出现在学生的已修课程集合中；
5. 新教学班不能与当前学期已选上的课程时间重叠；
6. 当前已选学分 + 新课程学分不能超过最大可选学分；
7. 教学班必须还有空位。

通过校验后：

- 生成 `X####` 形式的选课记录编号，写入当前时间；
- 选课状态为 `SEL_SELECTED`；
- 更新学生本学期学分、7×12 课表、开课记录已选人数和 `next_selection_no`；
- 如果 `out_selection` 非空，返回新建的选课记录。

本轮不处理满员候补：第 7 条失败时直接返回 `ENROLL_FULL`。

## 4. 退课

入口：

```c
EnrollmentResult enrollment_drop(AppState *app,
                                 Student *student,
                                 Offering *offering);
```

规则：

- 只退当前学期、状态为 `SEL_SELECTED` 的记录；
- 已完成的历史记录、候补中记录不能通过这个入口退掉；
- 从学生个人选课链表中摘除记录并释放；
- 更新本学期学分、清空该教学班占用的课表格子、减少开课记录已选人数；
- 记录编号不会回收，`next_selection_no` 保持不变。

候补递补未接入：退课后空出的容量暂时保持为空。

## 5. 结果码

`EnrollmentResult` 包含：

- `ENROLL_SELECTED`：选课成功；
- `ENROLL_DROPPED`：退课成功；
- `ENROLL_FULL`：课程容量已满；
- `ENROLL_NOT_CURRENT_TERM`：不是当前学期；
- `ENROLL_SAME_COURSE`：本学期已有同一课程的记录；
- `ENROLL_MISSING_PREREQUISITE`：先修课程未满足；
- `ENROLL_TIME_CONFLICT`：时间冲突；
- `ENROLL_CREDIT_LIMIT`：超过最大可选学分；
- `ENROLL_NOT_ENROLLED`：没有找到已选上的记录；
- `ENROLL_INVALID` / `ENROLL_NO_MEMORY`：数据无效或内存分配失败。

`enrollment_result_message` 提供对应的中文提示，后续菜单层可以直接使用。

## 6. 测试

```text
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc \
    src/hash_util.c src/student.c src/course.c src/codeset.c \
    src/waitlist.c src/offering.c src/selection.c src/app.c \
    src/csv.c src/fileio.c src/catalog.c src/enrollment.c \
    tests/test_business.c -o tests/test_business.exe
tests/test_business.exe
```

测试结果：

```text
PASS catalog_management
PASS course_modification_rules
PASS enrollment_rules
ALL BUSINESS TESTS PASSED
```

覆盖内容：

- 学生新增、重复、修改、删除、关联删除拦截；
- 课程新增、修改、先修校验、关联删除拦截；
- 课程被开课记录、其他课程先修关系、学生已修课程集合引用时的删除保护；
- 修改课程学分后历史成绩/获得学分不变，当前学期学分缓存按新学分数同步；
- 修改先修条件后，旧选课不失效，新选课按新条件校验；
- 选课成功、重复选同一课程、缺先修、时间冲突、超学分、满员、非当前学期；
- 退课成功后学分、课表、人数恢复，重复退课返回未选上；
- 失败选课不消耗记录编号、不创建选课记录；
- 生成编号从 `X0406` 开始、流水号正确递增。

原有 `test_hash_table`、`test_fileio` 和类型编译检查仍作为回归测试保留。

## 7. 下一步

下一步接入选课完整流程的最后一段：

- 满员时把选课记录转成 `SEL_WAITLISTED`，加入 FIFO 候补队列；
- 退课时按队列顺序自动寻找可递补学生；
- 递补前重新检查规则 1、先修、时间、学分和容量；
- 对原始数据中同学期同课程的另一教学班候补，按第 5 步的转班申请处理：递补成功时
  自动退出原教学班并转入候补教学班；规则1的加载校验只统计两条“已选上”记录。
