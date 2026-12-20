# 高校选课管理系统

一个用纯 C11 实现的控制台选课系统，数据保存在 UTF-8 CSV 文件中，当前学期从 `data/config.txt` 读取。项目是数据结构课程设计：核心数据结构和算法手写实现，不依赖数据库或第三方 C 库。

## 功能

- 学生、课程、开课记录的新增、修改、删除和查询
- 学号、课程号、开课记录编号唯一；关联数据存在时禁止物理删除
- 选课校验：当前学期、同课程唯一教学班、先修课程、时间冲突、学分上限、容量
- 满员时自动进入 FIFO 候补队列，退课时按顺序递补
- 候补递补前重新校验；已选同课程其他教学班时自动退出原教学班并转班
- 学生选课记录、候补队列、课程目录、开课列表查询
- 课表打印、学分统计、可直接选修推荐
- 分层控制台菜单、输入校验、未保存修改提醒、手动/退出保存
- 启动数据校验、CSV 六文件保存与加载往返

## 编译与运行

需要 64 位 GCC（支持 C11）和 PowerShell。在项目根目录（本文件所在目录）运行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
.\course_system.exe data
```

如果当前 PowerShell 的执行策略允许，也可以直接运行 `.\build.ps1`。还可以手动编译：

```powershell
$src = Get-ChildItem .\src\*.c | ForEach-Object { $_.FullName }
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc @src -o course_system.exe
.\course_system.exe
```

程序默认读取当前目录下的 `data`；也可以传入另一个数据目录，例如 `.\course_system.exe path\to\data`。程序启动时只读入内存，修改后按菜单提示保存；退出时如有未保存修改会确认。

### 菜单结构

```text
主菜单
├─ 学生管理：新增 / 修改 / 删除 / 查看
├─ 课程管理：新增 / 修改 / 删除 / 查看
├─ 开课记录管理：新增 / 修改（容量、时间、教师）/ 删除 / 查看
├─ 选课与退课：选课（满员候补）/ 退课（自动递补）/ 查看选课记录 / 查看候补队列
├─ 查询与推荐：课表 / 学分统计 / 推荐 / 选课记录 / 各类列表 / 候补队列
└─ 保存数据 / 退出
```

## 数据与规则

- 主数据：学生 50 人、课程 14 门、开课记录 29 个、选课记录 405 条、候补记录 11 条。
- 当前学期默认 `2026-2027-1`，由 `data/config.txt` 的 `current_term` 提供。
- 原始数据中仍有 **3 条规则1冲突**：学号 2026210002、2026210006、2026210010 同时拥有 C003 的 K003、K004 两条“已选上”记录。程序只报告，不自动删除。
- 原始数据中 9 条候补记录（K006 六条、K003 三条）按常识视为**转班申请**：候补成功时自动退出原教学班，保证最终只有一个教学班。
- 完整业务规则见 [docs/business-rules.md](docs/business-rules.md)。

## 测试

测试均用 `-Wall -Wextra -Wpedantic -Werror` 编译。详细命令、覆盖范围和预期输出见
[docs/07-tests-defense.md](docs/07-tests-defense.md)。

```text
test_hash_table     链地址法哈希表
test_fileio         CSV 读写、启动校验、六文件往返
test_business       数据管理、选课、退课、候补、转班
test_query          查询与推荐条件
```

`test_hash_table`、`test_fileio`、`test_business`、`test_query` 全部通过。还在 `$env:TEMP`
的数据副本上完成过脚本化菜单冒烟测试，不会修改仓库里的 `data/`。

## 项目结构

```text
finalproject/
├─ src/                纯 C11 源码
├─ tests/              C 测试和测试说明
├─ data/               运行数据（original/ 为原始备份）
├─ docs/               分步设计文档、最终报告、答辩材料
├─ build.ps1           构建脚本
└─ README.md
```

核心源码模块：

| 文件 | 职责 |
| --- | --- |
| `types.h` | 全部核心结构体、枚举和字段长度 |
| `hash_util.*` / `student.*` / `course.*` | 链地址法哈希表、Student/Course 节点管理 |
| `csv.*` / `fileio.*` | CSV 解析与写出、配置读取、加载校验 |
| `codeset.*` / `selection.*` / `waitlist.*` | 先修集合、选课记录链表、FIFO 链式队列 |
| `offering.*` / `app.*` | 开课记录链表、全局状态生命周期 |
| `catalog.*` | 学生/课程/开课记录业务管理、删除保护 |
| `enrollment.*` | 选课、退课、候补入队、递补、自动转班 |
| `query.*` | 课表、学分统计、推荐和列表打印 |
| `ui.*` / `main.c` | 多级菜单和程序入口 |

## 文档

- [文档索引](docs/README.md)
- [分步实现文档](docs/README.md)：从数据结构、哈希表、CSV、选课、候补到菜单
- [课程设计报告（Word）](docs/course-project-report.docx)
- [课程设计报告（PDF）](docs/course-project-report.pdf)
- [测试与答辩材料](docs/07-tests-defense.md)

## 已知限制

- 尚未提供学生主动取消候补的菜单。
- 课程扩容或自动转班释放出的空位不会立即触发递补，只在下一次退课时触发。
- 3 条原始重复选课记录需要人工处理，系统不自动决定删除哪一条。
- 控制台输入不支持撤销/重做，也不保存操作历史。
