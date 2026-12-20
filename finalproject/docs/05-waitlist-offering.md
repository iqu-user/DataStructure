# 第 5 步：候补队列、自动转班与开课记录管理

- 日期：2026-12-20
- 语言：C11
- 状态：已完成并通过测试
- 相关规则：[business-rules.md](business-rules.md)

## 1. 本步范围

本步接上第 4 步留下的两个部分：

1. 满员候补入队、退课后的 FIFO 自动递补、递补前重新校验；
2. 开课记录的新增、修改、删除。

对应代码：

- `src/enrollment.h/.c`：候补入队、退课递补、候补转班和递补前校验；
- `src/catalog.h/.c`：开课记录的新增、修改、删除；
- `src/offering.h/.c`：增加按编号摘除开课记录的接口；
- `src/fileio.c`：规则1只统计同一课程的两条“已选上”记录；
- `tests/test_business.c`：新增开课记录、候补和转班测试。

## 2. 满员入队与转班申请

`enrollment_select` 的资格校验顺序保持第 4 步的主体：

1. 学生和开课记录存在于当前状态；
2. 教学班属于当前学期；
3. 同课程教学班规则；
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
- 返回 `ENROLL_WAITLISTED`；第 4 步的 `ENROLL_FULL` 已不再使用。

### 规则1的按常识处理

- 若教学班有空位，且学生本学期已有同课程的“已选上”或“候补中”记录，拒绝直接选课。
- 若教学班已满，学生可以候补同课程的另一教学班，这视为**转班申请**。
- 一个学生同一课程最多有一个候补请求，且最终最多只能有一条“已选上”记录。
- 计算时间冲突时，忽略原同课程教学班占用的时间，因为递补成功时会先退出原教学班。
- 计算学分时，也先扣除原同课程教学班的学分，再加入新教学班的学分。

## 3. 退课、自动递补与自动转班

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
3. 队首满足全部条件时出队，状态改为 `SEL_SELECTED`；
4. 继续检查，直到没有空位、队列为空或队首无法递补。

递补前重新检查：

- 学生和开课记录仍然有效；
- 同一课程当前只有一个“已选上”教学班（原教学班可以在，但会在递补时自动退出）；
- 没有其他同课程的候补请求；
- 先修课程满足；
- 上课时间不冲突（忽略将被退出的原同课程教学班）；
- 学分不超过最大可选学分（按转班后的学分为准）。

### 递补时自动退出原教学班

若候补者当前已在同一课程的另一个教学班：

1. 从该学生的选课链表中移除原“已选上”记录；
2. 扣回原教学班的学分、清掉原课表占用、减少原教学班已选人数；
3. 将候补记录改为“已选上”，补上新教学班的学分、课表和已选人数；
4. 最终学生在同一课程只保留新教学班一条“已选上”记录。

如果队首仍因为先修、时间、学分或数据异常无法递补，本轮不递补、不出队、
不删除记录，并把 `WaitlistPromotionReport.head_blocked` 置为 1。

> 说明：自动转班释放的原教学班空位，不会立即触发原教学班自己的候补递补；
> 原教学班有候补时，需要后续的退课或管理操作再处理。这样可以避免自动转班之间
> 的连锁循环，也保持当前需求中“退课触发递补”的确定性。

### 对现有数据的直接影响

原始数据中有 9 条候补记录的学生已经选有同课程的另一教学班：

- K006 队首 2025210002 已经选中 K005（同属 C004）；
- K003 队首 2026210004 已经选中 K004（同属 C003）。

按转班规则处理：

- 退掉 K006 的任意一名已选学生后，队首 2025210002 会被递补，并自动退出 K005、
  进入 K006；K006 已选人数补回原数，K005 已选人数减少 1；
- K003 的候补同理，可以从 K004 转班到 K003；
- 这 9 条候补记录不再计为规则1冲突；
- 原始数据中仍有 3 名学生同时有 K003 和 K004 两条“已选上”C003 记录：
  2026210002、2026210006、2026210010。这 3 处仍报告为规则1冲突，不自动清理。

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
PASS waitlist_switch_section
ALL BUSINESS TESTS PASSED
```

覆盖内容：

- 满员时自动创建候补记录并追加到 FIFO 队尾；
- 队首按先到先得顺序转正，队列前进；
- 转正时同步学分、课表和已选人数；
- `H###` 队列编号递增；
- 已选同课程另一教学班时，候补递补会自动退出原教学班并转入新教学班；
- 开课记录新增、重复、修改、容量下限、时间冲突检测；
- 时间变更后同步学生课表；
- 开课记录删除保护（已有选课或候补时禁止删除）。

## 6. 当前限制与后续

第 6 步已经完成多级菜单、课表打印、学分统计和可直接选修推荐，见
[06-query-menu.md](06-query-menu.md)。

仍未实现：

- 候补取消（学生主动退出候补队列）；
- 自动转班释放原教学班空位后的立即递补；
- 开课记录容量增加后立即触发候补递补；
- 原始 3 条重复已选上记录的人工清理工具。

最终测试、报告与答辩材料见 [07-tests-defense.md](07-tests-defense.md)。
