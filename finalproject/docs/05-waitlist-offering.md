# 第 5 步：候补队列与开课记录管理

- 日期：2026-12-20
- 语言：C11
- 状态：已完成并通过测试
- 相关规则：[business-rules.md](business-rules.md)

## 1. 本步范围

本步接上第 4 步留下的两个部分：

1. 满员候补入队、退课后的 FIFO 自动递补、递补前重新校验；
2. 开课记录的新增、修改、删除。

对应代码：

- `src/enrollment.h/.c`：候补入队、退课递补、FIFO 和递补前校验；
- `src/catalog.h/.c`：开课记录的新增、修改、删除；
- `src/offering.h/.c`：增加按编号摘除开课记录的接口；
- `tests/test_business.c`：新增开课记录和候补测试。

## 2. 满员入队

`enrollment_select` 的资格校验顺序保持第 4 步不变：

1. 学生和开课记录存在于当前状态；
2. 教学班属于当前学期；
3. 同一学生同学期同课程号只能有一个教学班记录；
4. 先修课程已修完；
5. 上课时间不冲突；
6. 本学期已选学分不超过最大可选学分；
7. 如果教学班还有空位，转为“已选上”；否则进入候补。

满员时创建一个状态为 `SEL_WAITLISTED` 的选课记录：

- 记录编号继续使用 `X####`；
- 候补队列编号使用 `H###`；
- `selection.select_time` 和 `wait_node.enqueue_time` 使用同一时间；
- 追加到该教学班 FIFO 队列的队尾；
- 不修改本学期学分、课表和开课记录已选人数；
- 返回 `ENROLL_WAITLISTED`，第 4 步的 `ENROLL_FULL` 已不再使用。

如果入队分配失败，刚创建的选课记录会被撤销，编号不递增。

## 3. 退课与自动递补

`enrollment_drop` 的签名更新为：

```c
EnrollmentResult enrollment_drop(AppState *app,
                                 Student *student,
                                 Offering *offering,
                                 WaitlistPromotionReport *out_promotion);
```

退课成功后：

1. 释放该学生占用的课表和本学期学分缓存，减少开课记录已选人数；
2. 只要开课记录还有空位、队列非空，就检查队首；
3. 队首满足全部条件时出队，状态改为 `SEL_SELECTED`，并补上本学期学分、课表、
   已选人数；
4. 继续检查，直到没有空位、队列为空或队首无法递补。

递补前重新检查：

- 学生和开课记录仍然有效；
- 同一学生同学期同课程号不能出现另一条教学班记录；
- 先修课程满足；
- 上课时间不冲突；
- 学分不超过最大可选学分。

### 递补队首不合格时的策略

第 5 步采用保守策略：**队首不合格时不递补、不出队、不删除记录，队列保持不变**。
`WaitlistPromotionReport.head_blocked` 会置为 1，本次退课的
`promoted_count` 为 0。

这样不会在没有说明的情况下删除原始数据中的候补记录。缺点是不合格的队首会阻塞
后面的候补者，需要后续人工清理或增加单独的处理策略。

### 对现有数据的直接影响

原始数据中有 9 条候补记录的学生已经选有同课程的另一教学班：

- K006 队首 2025210002 已经选中 K005（同属 C004）；
- K003 队首 2026210004 已经选中 K004（同属 C003）。

因此，在这 9 条候补记录存在时，退掉 K006 或 K003 会让递补在队首被阻塞，不会自动
录用这个人。K007 的两名候补学生没有同课程冲突，可以正常递补。

这是严格按规则 1 校验得到的结果。如果以后决定允许“候补转教学班”，就需要先把
学生从原教学班移除，再转正；这属于新的规则，需要单独确认。

## 4. 开课记录管理

新增接口：

```c
CatalogResult catalog_offering_add(AppState *app, const Offering *input);
CatalogResult catalog_offering_update(AppState *app, const char *id, const Offering *input);
CatalogResult catalog_offering_delete(AppState *app, const char *id);
```

约束：

- 开课记录编号是主键，不能修改；
- 课程和开课学期在新增后不可修改；
- 可修改容量、星期、起止节次和授课教师；
- 容量不能小于已选人数；
- 新增或改时间时，检查该教学班当前已选学生是否会和其它课程时间冲突；
- 合法的时间修改会同步更新这些学生的课表缓存；
- 删除时检查是否还有选课记录或候补记录；
- 课程扩容目前不会自动触发候补递补；下一次退课发生时才会触发递补。

## 5. 测试

编译命令：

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
PASS offering_management
PASS waitlist_fifo
PASS waitlist_blocked_head
ALL BUSINESS TESTS PASSED
```

覆盖内容：

- 满员时自动创建候补记录并追加到 FIFO 队尾；
- 队首按先到先得顺序转正，队列前进；
- 转正时同步学分、课表和已选人数；
- `H###` 队列编号递增；
- 队首有冲突时不递补并返回 `head_blocked`；
- 开课记录新增、重复、修改、容量下限、时间冲突检测；
- 时间变更后同步学生课表；
- 开课记录删除保护（已有选课或候补时禁止删除）。

## 6. 当前限制与下一步

尚未完成：

- 候补取消（学生主动退出候补队列）；
- 开课记录容量增加后立即触发候补递补；
- 多级菜单（学生/课程/开课记录管理、选课、候补、查询）；
- 课表打印、学分统计、可直接选修推荐；
- 项目报告和答辩准备。
