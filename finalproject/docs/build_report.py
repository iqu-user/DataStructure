"""Build the Markdown and Word versions of the course-design report."""

from pathlib import Path

from docx import Document
from docx.enum.table import WD_CELL_VERTICAL_ALIGNMENT, WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_TAB_ALIGNMENT, WD_TAB_LEADER
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt, RGBColor

ROOT = Path(__file__).resolve().parent
OUTPUT_DOCX = ROOT / "course-project-report.docx"
OUTPUT_MD = ROOT / "course-project-report.md"
ARCH_IMAGE = ROOT / "images" / "system-architecture.png"

BODY_FONT = "宋体"
HEADING_FONT = "微软雅黑"
CODE_FONT = "Consolas"


def H1(text):
    return ("h1", text)


def H2(text):
    return ("h2", text)


def P(text):
    return ("p", text)


def BULLETS(items):
    return ("bullets", items)


def TABLE(caption, headers, rows):
    return ("table", caption, headers, rows)


def CODE(text):
    return ("code", text.strip("\n"))


def IMAGE(filename, caption):
    return ("image", filename, caption)


def content_blocks():
    return [
        H1("1 绪论"),
        H2("1.1 项目背景"),
        P("选课管理是高校教务工作的重要组成部分。每学期需要处理学生基本资料、课程目录、"
          "开课记录、选课记录、成绩、学分和候补队列等多类数据。若用简单的线性数组实现，"
          "按键查找、容量变化和候补顺序管理都会变得低效或容易出错。本项目以数据结构课程"
          "设计为背景，使用纯 C11 设计并实现一个可运行的高校选课管理系统。"),
        P("系统采用“手写核心数据结构 + CSV 文件存储 + 控制台分层菜单”的方案。学生和"
          "课程使用链地址法哈希表，开课记录使用单链表，个人选课记录使用单链表，每个教学班"
          "有一个链式 FIFO 候补队列，课表使用 7×12 的指针矩阵。业务层在此之上实现基础数据"
          "管理、选课、退课、候补递补、自动转班、课表打印、学分统计和推荐。"),
        H2("1.2 设计目标"),
        BULLETS([
            "使用纯 C11，不引入第三方 C 库；核心数据结构手写实现。",
            "支持学生、课程和开课记录的新增、修改、删除与查询，并在有业务关联时禁止物理删除。",
            "按当前学期进行选课和退课，正确校验同课程唯一教学班、先修课程、时间冲突、"
            "学分上限和课程容量。",
            "满员时自动进入 FIFO 候补队列，退课时自动递补，递补前重新校验资格。",
            "用统一的 CSV 格式保存全部数据，启动时读取数据并校验、重建派生缓存。",
            "提供多级菜单、课表、学分统计、推荐选课和完整可演示的控制台界面。",
        ]),
        H2("1.3 开发与运行环境"),
        BULLETS([
            "语言标准：ISO C11。",
            "编译器：GCC，建议编译选项为 -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror。",
            "运行平台：Windows 控制台（PowerShell 构建脚本），纯标准 C 代码也便于移植到其它平台。",
            "存储方式：data 目录下的 config.txt 与五个 UTF-8 CSV 文件。",
            "测试方式：四组 C 测试程序加基于数据副本的脚本化菜单冒烟测试。",
        ]),
        H2("1.4 报告结构"),
        P("第 2 章分析功能需求和业务规则；第 3 章说明总体结构与模块划分；第 4 章介绍核心"
          "数据结构；第 5 章说明关键算法；第 6 章给出测试方法与测试结果；第 7 章总结工作"
          "并讨论不足与改进方向。文末附有参考文献、运行命令和菜单结构。"),

        H1("2 需求分析"),
        H2("2.1 功能需求"),
        TABLE(
            "表2-1 功能需求",
            ["模块", "主要功能"],
            [
                ["学生管理", "新增、修改、删除学生；查看学生列表；学号不可变，有选课记录时禁止删除。"],
                ["课程管理", "新增、修改、删除课程；查看课程目录；课程号不可变，有开课/先修/已修引用时禁止删除。"],
                ["开课记录管理", "新增、修改容量、星期、起止节次、教师；删除；查看列表。"],
                ["选课与退课", "按规则选课；满员时入候补；退课后自动递补；查看选课记录与候补队列。"],
                ["查询与推荐", "打印课表、学分统计、推荐可选课程、各类列表和候补队列。"],
                ["数据持久化", "启动加载配置和 CSV；启动校验；手动保存和退出保存。"],
            ],
        ),
        H2("2.2 业务规则"),
        P("系统在原始数据规则基础上，按常识进一步细化了操作口径："),
        BULLETS([
            "同一学生、同一学期、同一门课程最终只能有一条“已选上”记录。判断依据是课程号，"
            "不是开课记录编号。",
            "直接选课时，如果本学期已有同课程的“已选上”或“候补中”记录，就拒绝再选其他教学班。",
            "已选上某课程的一个教学班时，可以候补同一课程已满员的另一教学班，这视为转班申请；"
            "候补递补成功时自动退出原教学班。同一课程最多保留一个候补请求。",
            "学生存在选课记录时禁止删除；课程存在开课记录、其他课程先修引用或学生已修集合引用时"
            "禁止删除；开课记录存在选课或候补记录时禁止删除。",
            "修改课程学分或先修条件不回算历史成绩和已获得学分。修改学分时重算当前学期仍在修读"
            "课程的 current_credits 缓存；新先修条件只影响之后的选课。",
            "当前学期由 data/config.txt 的 current_term 提供，读取到 AppState.current_term，"
            "业务函数不硬编码学期字符串。默认值为 2026-2027-1。",
            "满员候补按 FIFO 顺序出队；递补前重新校验先修、时间、学分、同课程规则等。",
        ]),
        H2("2.3 数据规模与约束"),
        P("原始 data 目录包含学生 50 人、课程 14 门、开课记录 29 个、选课记录 405 条（其中"
          "候补记录 11 条）。这些数据是系统启动时的默认数据集，也是文件往返测试的基准。"),
        P("原始数据存在规则冲突。按当前口径，仅将同一课程的两条“已选上”记录计为规则1冲突："
          "学号 2026210002、2026210006、2026210010 都同时选中了 C003 的 K003 和 K004，"
          "共 3 处。另有 9 条候补（K006 六条、K003 三条）的学生已经在本课程另一个教学班"
          "就读，按转班申请处理，不算规则冲突。加载时报告 3 条警告，不自动修改原始数据。"),
        P("系统运行在单进程控制台环境，不涉及多用户并发、事务和锁；每次启动从 data 读入内存，"
          "退出时由用户确认是否将修改写回 CSV。"),

        H1("3 总体设计"),
        H2("3.1 分层结构"),
        IMAGE("system-architecture.png", "图3-1 系统分层结构"),
        P("表示层负责控制台菜单、输入校验和保存提示；业务层实现基础数据管理、选课退课、"
          "候补转班、查询推荐；数据访问层负责 CSV、配置文件和加载校验；数据结构层提供哈希表、"
          "链表、队列和课表等手写结构。所有模块共享 AppState 中的学生表、课程表、开课记录"
          "链表、当前学期和编号计数器。"),
        H2("3.2 模块划分"),
        TABLE(
            "表3-1 主要源文件与职责",
            ["文件", "职责"],
            [
                ["types.h", "核心结构体、枚举、字段长度和数组维度。"],
                ["hash_util.c / student.c / course.c", "djb2 哈希、链地址法学生/课程哈希表及扩容。"],
                ["csv.c / fileio.c", "CSV 词法拆分、读取、写出、配置和加载校验。"],
                ["codeset.c / selection.c / waitlist.c", "先修集合、选课记录链表、链式 FIFO 队列。"],
                ["offering.c / app.c", "开课记录单链表和 AppState 生命周期。"],
                ["catalog.c", "学生/课程/开课记录增删改、删除保护、课程和开课规则。"],
                ["enrollment.c", "选课资格、候补入队、递补、自动转班、退课。"],
                ["query.c", "课表、学分统计、推荐和各类列表输出。"],
                ["ui.c / main.c", "多级菜单、输入校验、保存流程、程序入口。"],
            ],
        ),
        H2("3.3 数据流与状态生命周期"),
        BULLETS([
            "启动：app_init 创建学生/课程哈希表；fileio_load_all 读取 config 和 CSV，临时保存"
            "原始数据，重建学生选课链表、候补队列、课表和学分/已选人数缓存，并与文件字段对比。",
            "运行：UI 调 catalog 做基础管理，调 enrollment 做选课/退课/候补，调 query 做只读统计。",
            "保存：fileio_save_all 写回 config.txt、students.csv、courses.csv、offerings.csv、"
            "selections.csv 和 waitlist.csv。",
            "退出：app_destroy 按“候补队列 → 选课记录 → 哈希表”的顺序释放，避免重复释放或悬空引用。",
        ]),
        H2("3.4 构建与运行"),
        CODE(
            "在 finalproject 目录下：\n"
            "powershell -NoProfile -ExecutionPolicy Bypass -File .\\build.ps1\n"
            ".\\course_system.exe\n\n"
            "如果 PowerShell 执行策略允许，也可以直接运行 .\\build.ps1。\n"
            "等价的手动编译命令：\n"
            "$src = Get-ChildItem .\\src\\*.c | ForEach-Object { $_.FullName }\n"
            "gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc @src -o course_system.exe"
        ),

        H1("4 数据结构设计"),
        H2("4.1 核心结构体"),
        TABLE(
            "表4-1 核心数据结构",
            ["结构", "主要字段", "设计说明"],
            [
                ["Student", "学号、姓名、性别、专业、班级、年级、学分缓存、已修集合、选课链表、课表",
                 "学号作为哈希表键；学分和课表是派生缓存。"],
                ["Course", "课程号、名称、类型、学分、开课学期、先修集合、hash_next",
                 "课程号作为哈希表键；先修集合用于资格检查。"],
                ["Offering", "编号、课程指针、容量、星期、起止节次、已选人数、教师、学期、候补队列、next",
                 "单链表稳定保存，选课记录中保存 Offering 指针。"],
                ["Selection", "记录编号、学生指针、开课记录指针、选课时间、状态、成绩、获得学分、next",
                 "每个学生一条选课链表；状态区分已完成、已选上、候补中。"],
                ["WaitNode / WaitQueue", "排队编号、入队时间、Selection 指针、next；head、tail、count",
                 "链式 FIFO，只从 tail 入队、head 出队。"],
                ["CodeSet", "最多 64 个课程号加 count", "用于已修课程集合和先修课程集合。"],
            ],
        ),
        H2("4.2 哈希表"),
        P("学生哈希表和课程哈希表都采用链地址法，键为学号和课程号字符串。哈希函数采用 djb2："
          "初始值 5381，逐字符执行 h = h × 33 + c。桶下标为 hash % capacity。"),
        P("初始容量学生表为 97，课程表为 23；扩容时从内置素数表中选择下一个更大的素数容量。"
          "插入前检查 (size+1)/capacity 是否超过 0.75，超过就创建新桶数组、重新挂链并释放旧桶。"
          "平均查找/插入/删除为 O(1)，最坏 O(n)；同一主键重复插入返回 TABLE_DUPLICATE。"),
        H2("4.3 链表与候补队列"),
        BULLETS([
            "开课记录用不带哨兵的单链表保存。数组扩容时指针会失效，而单链表节点地址稳定，"
            "因此 Selection.offering 和 Student.timetable 中的指针始终有效。",
            "每个学生维护一条 Selection 单链表，保存该学生的历史、当前和候补记录；查找/删除"
            "按该学生记录数线性扫描。",
            "每个 Offering 有一个 WaitQueue，结点保存排队编号、入队时间和候补选课记录指针。"
            "入队修改 tail，出队修改 head，均为 O(1)。",
            "候补记录和选课记录分开编号：选课记录用 X####，候补排队编号用 H###，并分别由"
            "AppState 的 next_selection_no、next_waitlist_no 维护。",
        ]),
        H2("4.4 课表与派生缓存"),
        P("Student.timetable 是 Offering* timetable[7][12] 的二维指针数组。当前学期已选上的"
          "教学班占用对应星期和节次的格子；选课、退课、自动转班、修改开课时间都会同步更新。"
          "课表只保存指针，不复制开课记录。检查时间冲突时，只需查看新教学班起止节次范围内的"
          "格子是否已被其他 Offering 占用，单次检查至多 12 个格子。"),
        P("Student.current_credits、earned_credits、completed_courses 以及 Offering.enrolled_count"
          " 都是派生缓存。加载时由选课明细重建。修改课程学分时当前学期已选上记录的学分缓存会"
          "重算；历史完成的 grade 和 earned_credits 不改。"),
        H2("4.5 所有权与释放顺序"),
        P("AppState 统一拥有全部动态对象。Selection 引用 Offering 和 Student，WaitNode 引用"
          "Selection，但它们不拥有被引用对象。app_destroy 的顺序是：先销毁开课记录链表及其"
          "候补队列，再遍历学生释放个人选课记录链表，最后销毁学生和课程哈希表。删除学生、"
          "课程或开课记录前，业务层先检查是否仍有关联记录，避免留下悬空指针。"),

        H1("5 核心算法与实现"),
        H2("5.1 CSV 加载、配置与校验"),
        P("fileio_load_all 先读取 data/config.txt 中的 current_term，再依次读取 students.csv、"
          "courses.csv、offerings.csv、selections.csv、waitlist.csv。CSV 解析器支持 UTF-8 BOM、"
          "带逗号的引号字段、双引号转义和空行，不支持的字段内换行会报结构性错误。"),
        P("读入后，系统分配并关联学生、课程、开课记录，创建各开课记录的候补队列；随后根据"
          "选课明细重建学生选课链表、当前课表、本学期学分、已获得学分、已修课程集合、开课"
          "记录已选人数和候补队列，并统计与文件缓存不一致的地方。原始数据加载结果为：50 名"
          "学生、14 门课程、29 条开课记录、405 条选课记录、11 条候补，规则1冲突 3 处，"
          "其他警告 0 条。"),
        P("fileio_save_all 将六个文件写回指定目录。测试先将 data 读入并保存到临时目录，再"
          "逐字节比较六个文件；原始数据往返后内容一致。"),
        H2("5.2 链地址法哈希表"),
        P("哈希表的每一行代码都手写实现：hash_string 计算 djb2 值；插入前处理重复键并检查"
          "装载因子，必要时用新的素数容量重建所有桶；删除时在对应桶链中摘除节点并释放。"
          "student_table_for_each 和 course_table_for_each 用于统计、保存和业务检查。"),
        H2("5.3 选课资格校验"),
        P("enrollment_select 的执行顺序为：确认真实的学生和开课记录 → 检查当前学期 → 判断"
          "是否有空位和同课程规则 → 检查先修课程 → 检查时间冲突 → 检查学分上限 → 生成编号"
          "并写入。"),
        BULLETS([
            "有空位：若该学生本学期已有同课程的已选上或候补中记录，返回 ENROLL_SAME_COURSE。",
            "已满员：允许已选同课程另一个教学班的学生候补，作为转班申请；若已有另一条同课程"
            "候补请求或选中超过一个同课程教学班，则拒绝。",
            "转班资格检查时，时间冲突会忽略原同课程教学班占用的时间，学分也会先扣除原教学班"
            "学分再加入新教学班学分。",
            "选课成功后：增加当前学分、填课表、增加开课记录已选人数、写选课记录并递增编号；"
            "候补成功后：创建 SEL_WAITLISTED 记录、H### 编号、追加到队尾，不占学分和课表。",
            "入队失败时撤销刚创建的选课记录，失败操作不消耗 next_selection_no 或 next_waitlist_no。",
        ]),
        H2("5.4 候补 FIFO、递补与自动转班"),
        P("enrollment_drop 只允许退当前学期状态为“已选上”的记录。退课成功后："),
        CODE(
            "1. 从学生选课链表移除记录，释放记录；\n"
            "2. 减去本学期学分、清掉课表格子、减少开课记录已选人数；\n"
            "3. while 有空位且候补队列非空：\n"
            "     取出队首候选；重新校验先修、时间、学分、同课程规则；\n"
            "     若候选已在本课程另一教学班，先移除原已选记录并更新原教学班；\n"
            "     将候补记录改成 SEL_SELECTED，补学分/课表/已选人数，出队；\n"
            "     若队首不合格，head_blocked=1，队列保持不变。"
        ),
        P("自动转班的规则来自“同一课程只能有一个教学班”的常识解释：选课中允许同一课程一个"
          "已选上教学班加一个候补请求；真正递补时，先退出原教学班再进入新教学班。因此原始"
          "数据中 K006、K003 的 9 条候补转班记录都能在有人退课时按 FIFO 正常处理。自动转班"
          "释放出的原教学班空位不会立即触发原教学班自己的候补队列，以避免递归和循环；需要后"
          "续退课或管理操作再处理。"),
        H2("5.5 基础数据管理与删除保护"),
        P("catalog 模块提供学生、课程、开课记录的增删改。主键（学号、课程号、开课记录编号）"
          "不允许修改；开课记录的课程和学期创建后也不可改。删除操作先做关联检查："),
        BULLETS([
            "学生有任意选课记录（历史、已选或候补）时禁止删除；",
            "课程有开课记录、被其它课程先修引用或出现在学生已修集合中时禁止删除；",
            "开课记录有任意选课记录或候补记录时禁止删除。",
        ]),
        P("修改课程学分时，历史完成的成绩/获得学分保持不变，仅重算当前学期已选上课程的"
          " current_credits 缓存。开课记录修改时间前，会先遍历所有选了该教学班的学生，检查"
          "新时间是否与他们其它课程冲突；通过后先清旧课表格子，再写入新格子。减少容量不能"
          "低于已选人数。"),
        H2("5.6 查询、推荐与菜单"),
        P("query_print_timetable 按星期顺序扫描 7×12 课表，将连续同一 Offering 的节次合并"
          "为“第 a-b 节”，输出课程号、课程名和教师。query_print_credit_summary 输出本学期"
          "已选学分/最大可选学分、已获得学分、已修课程数和已完成/已选上/候补中的记录条数。"),
        P("query_offering_is_recommendable 同时检查：当前学期、有空位、未修过该课程、本学期"
          "没有该课程已选上或候补中记录、先修课程齐全、无时间冲突、加入后学分不超过上限。"
          "满员教学班不直接推荐，但可以手动选课进入候补。query_print_recommendations 遍历"
          "全部开课记录，输出满足条件的教学班及余量。"),
        P("ui 模块把上述操作组织成主菜单和子菜单。菜单序号用 strtol 检查；字符串检查长度，"
          "整数字段检查上下限；更新时直接回车保持原值，新增/必填项直接回车取消。所有修改"
          "先保存在内存中，exit 时若有 dirty 标记则询问是否保存。"),

        H1("6 系统测试"),
        H2("6.1 测试方法"),
        P("测试分为自动测试和界面冒烟测试。自动测试是四个独立的 C 程序，全部以 C11 和"
          " -Wall -Wextra -Wpedantic -Werror 编译。冒烟测试在 $env:TEMP 下的数据副本上，"
          "通过标准输入驱动真实 course_system.exe，并检查退出码、界面输出和保存后的 CSV。"),
        H2("6.2 自动测试结果"),
        TABLE(
            "表6-1 自动测试结果",
            ["测试程序", "主要覆盖", "结果"],
            [
                ["test_hash_table", "djb2、链地址法、扩容、重复键、删除、空参数", "4 个 PASS"],
                ["test_fileio", "CSV 拆分、数据加载、六文件往返、缺失目录", "4 个 PASS"],
                ["test_business", "基础管理、选课、退课、开课管理、FIFO、自动转班", "6 个 PASS"],
                ["test_query", "课表格式、推荐的正例和各类排除条件", "1 个 PASS"],
            ],
        ),
        CODE(
            "PASS hash_util\n"
            "PASS invalid_arguments\n"
            "PASS student_table\n"
            "PASS course_table\n"
            "ALL HASH TABLE TESTS PASSED\n\n"
            "PASS csv_split\n"
            "PASS load_dataset\n"
            "PASS roundtrip\n"
            "PASS missing_directory\n"
            "ALL FILE IO TESTS PASSED\n\n"
            "PASS catalog_management\n"
            "PASS course_modification_rules\n"
            "PASS enrollment_rules\n"
            "PASS offering_management\n"
            "PASS waitlist_fifo\n"
            "PASS waitlist_switch_section\n"
            "ALL BUSINESS TESTS PASSED\n\n"
            "PASS query_recommendation\n"
            "ALL QUERY TESTS PASSED"
        ),
        H2("6.3 菜单冒烟测试"),
        BULLETS([
            "新增学生 T900000001、T900000002；为 C014 新增 K990（容量 1，星期六第 7-8 节）；"
            "T900000001 选上，T900000002 进入候补；退掉 T900000001 后 T900000002 自动递补，"
            "查询其学分 2、已选上 1 条、候补 0 条；退出保存后重新读取 CSV 验证。",
            "在原始数据副本上退掉 K006 的 2025210001：队首 2025210002 从 K005 转班到 K006，"
            "K005 已选人数从 6 降到 5、K006 补回 10，候补队列从 6 人变为 5 人。",
            "课程管理菜单完成新增 C990、修改学分和先修课程、删除，界面的成功提示和保存结果正确。",
        ]),
        H2("6.4 已发现并修复的问题"),
        BULLETS([
            "最初满员时只返回 ENROLL_FULL，没有创建候补记录；后续改为创建 SEL_WAITLISTED 并"
            "入队，队首不合格时保留队列并设置 head_blocked。",
            "最初把 9 条“已选上 + 同课程候补”也统计为冲突；按常识解释为转班申请后，"
            "冲突统计从 12 条降为 3 条，递补时自动退出原教学班。",
            "修改开课时间若不更新学生课表会造成状态不一致；已实现先检查所有当前已选学生的"
            "时间冲突，再同步课表。",
            "退出时直接丢弃未保存修改会丢失操作；已加入 dirty 标记和退出前保存确认。",
        ]),
        H2("6.5 边界与限制"),
        P("系统测试没有覆盖多线程并发和断电事务，也没有实现候补取消、扩容后立即递补、自动"
          "转班释放原空位后的立即递补。原始 3 条双教学班冲突保留报告，由人工决定如何处理。"),

        H1("7 总结与展望"),
        H2("7.1 工作总结"),
        BULLETS([
            "完成了从 CSV、核心数据结构到业务逻辑、查询统计和交互菜单的完整流程。",
            "手写了链地址法学生/课程哈希表、单链表、FIFO 候补队列和课表矩阵，并在真实数据上"
            "验证了查找、删除、扩容、候补和自动转班。",
            "形成一套可重复的构建和测试方式：build.ps1、四个 C 测试程序和脚本化菜单冒烟测试。",
            "对原始数据的 3 条真实冲突保持透明报告，没有擅自修改原始备份。",
        ]),
        H2("7.2 不足与改进方向"),
        BULLETS([
            "增加候补取消功能，并支持在取消后修复候补队列。",
            "课程扩容或自动转班释放空位后，自动触发相应候补队列的递补，并防止递归循环。",
            "增加原始重复选课记录的人工清理工具，让管理员选择保留哪一条记录。",
            "加入操作日志、撤销/重做和保存前备份；对 CSV 写入采用临时文件加替换，减少中途失败风险。",
            "为推荐增加排序策略（如先修匹配度、时间偏好、学分余量），并支持导出个人课表。",
            "增加自动化界面测试和内存检查工具；当前是单进程控制台程序，尚未考虑并发访问。",
        ]),

        H1("参考文献"),
        P("[1] ISO/IEC 9899:2011, Information technology — Programming languages — C."),
        P("[2] 严蔚敏, 吴伟民. 数据结构（C语言版）. 北京: 清华大学出版社."),
        P("[3] Thomas H. Cormen, Charles E. Leiserson, Ronald L. Rivest, Clifford Stein. "
          "Introduction to Algorithms. MIT Press."),
        P("[4] Brian W. Kernighan, Dennis M. Ritchie. The C Programming Language. "
          "Prentice Hall."),
        P("[5] 中国国家标准化管理委员会. GB/T 8567—2006 计算机软件文档编制规范."),

        H1("附录 A 运行与测试命令"),
        CODE(
            "cd finalproject\n"
            "powershell -NoProfile -ExecutionPolicy Bypass -File .\\build.ps1\n"
            ".\\course_system.exe\n\n"
            "# 以业务测试为例，其余三组测试命令见 docs\\07-tests-defense.md：\n"
            "gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc `\n"
            "  src\\hash_util.c src\\student.c src\\course.c src\\codeset.c src\\waitlist.c `\n"
            "  src\\offering.c src\\selection.c src\\app.c src\\csv.c src\\fileio.c `\n"
            "  src\\catalog.c src\\enrollment.c tests\\test_business.c -o business_test.exe\n"
            ".\\business_test.exe\n\n"
            "详细构建命令和预期输出见 docs\\07-tests-defense.md。"
        ),
        H1("附录 B 菜单结构"),
        CODE(
            "主菜单\n"
            "1. 学生管理\n"
            "2. 课程管理\n"
            "3. 开课记录管理\n"
            "4. 选课与退课（含候补）\n"
            "5. 查询与推荐（课表/学分/推荐）\n"
            "6. 保存数据\n"
            "0. 退出\n\n"
            "选课与退课：\n"
            "1. 选课（满员时自动加入候补）\n"
            "2. 退课（自动尝试候补递补）\n"
            "3. 查看某学生的选课记录\n"
            "4. 查看某教学班的候补队列\n"
            "0. 返回主菜单"
        ),
        H1("附录 C 桌面图形界面增补（第 8 步）"),
        P("为满足可视化界面的展示需求，在保留原有控制台程序的同时，本项目使用纯 C11 与 "
          "Win32 API 新增了 Windows 原生桌面界面 course_system_gui.exe。桌面版继续调用原有 "
          "catalog、enrollment、fileio、query 模块，没有复制或绕过选课、候补和转班规则，"
          "也不需要额外的运行库或浏览器。"),
        IMAGE("gui-overview.png", "图C-1 桌面界面：系统概览（截图为测试数据副本）"),
        P("界面采用固定布局：左侧为概览、学生管理、课程管理、教学班管理、选课/退课、"
          "查询/推荐六个导航项；右侧显示当前页的表格或查询结果。顶部显示当前学期与“保存数据”"
          "按钮，底部显示最近一次保存状态和数据目录。"),
        BULLETS([
            "学生、课程、教学班管理：表格列出数据，选中一行后编辑或删除；新增/编辑使用弹窗表单，"
            "输入长度和整数范围有校验，主键不可修改。",
            "选课/退课：先选择学生，再在教学班列表中选择目标；状态显示已选上、候补中、已满或可选；"
            "操作结果由 enrollment 返回，资格不符时弹出具体原因。",
            "查询/推荐：课表、学分统计、推荐课程和选课记录显示在只读多行文本框中；切换学生会清除旧结果。",
            "保存：每次修改成功后自动调用 fileio_save_all 写回 CSV；右上角按钮可手动再次保存；"
            "保存失败会提示并在退出前确认。",
        ]),
        P("桌面测试在 $env:TEMP 的数据副本上进行：通过桌面自动化实际新增了一名学生、打开并提交"
          "新增教学班表单、选上新建的 K990 并查询课表；界面显示成功提示，写回的 CSV 中可见"
          "新增学生、选课记录和更新后的已选人数。详细记录和界面截图见 docs/08-desktop-gui.md。"),
        CODE(
            "powershell -NoProfile -ExecutionPolicy Bypass -File .\\build.ps1\n"
            ".\\course_system_gui.exe\n\n"
            "# 原有控制台版仍然可用：\n"
            ".\\course_system.exe data"
        ),
        P("新增源码位于 src/gui.c，构建脚本会同时生成 course_system_gui.exe 与 "
          "course_system.exe。桌面界面为 Windows 专用，Linux/macOS 使用控制台版。"),
    ]


COVER_FIELDS = [
    ("专    业", "________________"),
    ("班    级", "________________"),
    ("姓    名", "________________"),
    ("学    号", "________________"),
    ("指导教师", "________________"),
    ("完成日期", "2026 年 12 月 20 日"),
]


ABSTRACT = (
    "本报告设计并实现了一个纯 C11 编写的高校选课管理系统。系统以链地址法哈希表管理学生"
    "和课程，以单链表管理开课记录与学生选课记录，以链式 FIFO 队列管理满员候补，并使用"
    "7×12 的课表指针矩阵进行时间冲突检查。在此基础上实现了基础数据管理、选课退课、候补"
    "入队与递补、自动转班、开课记录管理、课表打印、学分统计、推荐选课和多级菜单。数据"
    "采用 UTF-8 CSV 与统一配置保存，启动时重建派生缓存并报告数据冲突。四组 C 测试与多"
    "组控制台菜单冒烟测试均通过，原始数据六个文件保存往返一致。"
)

KEYWORDS = "数据结构；选课系统；链地址法；哈希表；候补队列；C11"

# Page numbers for the generated report (verified against the rendered PDF).
PAGE_MAP = {
    "1 绪论": 5,
    "1.1 项目背景": 5,
    "1.2 设计目标": 5,
    "1.3 开发与运行环境": 5,
    "1.4 报告结构": 6,
    "2 需求分析": 7,
    "2.1 功能需求": 7,
    "2.2 业务规则": 7,
    "2.3 数据规模与约束": 8,
    "3 总体设计": 9,
    "3.1 分层结构": 9,
    "3.2 模块划分": 9,
    "3.3 数据流与状态生命周期": 10,
    "3.4 构建与运行": 10,
    "4 数据结构设计": 11,
    "4.1 核心结构体": 11,
    "4.2 哈希表": 11,
    "4.3 链表与候补队列": 12,
    "4.4 课表与派生缓存": 12,
    "4.5 所有权与释放顺序": 12,
    "5 核心算法与实现": 13,
    "5.1 CSV 加载、配置与校验": 13,
    "5.2 链地址法哈希表": 13,
    "5.3 选课资格校验": 13,
    "5.4 候补 FIFO、递补与自动转班": 14,
    "5.5 基础数据管理与删除保护": 14,
    "5.6 查询、推荐与菜单": 15,
    "6 系统测试": 16,
    "6.1 测试方法": 16,
    "6.2 自动测试结果": 16,
    "6.3 菜单冒烟测试": 17,
    "6.4 已发现并修复的问题": 17,
    "6.5 边界与限制": 17,
    "7 总结与展望": 18,
    "7.1 工作总结": 18,
    "7.2 不足与改进方向": 18,
    "参考文献": 19,
    "附录 A 运行与测试命令": 20,
    "附录 B 菜单结构": 21,
    "附录 C 桌面图形界面增补（第 8 步）": 22,
}


def set_east_asia(run, name):
    run.font.name = name
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.rFonts
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    rfonts.set(qn("w:ascii"), name)
    rfonts.set(qn("w:hAnsi"), name)
    rfonts.set(qn("w:eastAsia"), name)


def set_style_font(style, name, size, bold=False, color=None):
    style.font.name = name
    style.font.size = Pt(size)
    style.font.bold = bold
    if color is not None:
        style.font.color.rgb = RGBColor(*color)
    rpr = style.element.get_or_add_rPr()
    rfonts = rpr.rFonts
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    rfonts.set(qn("w:ascii"), name)
    rfonts.set(qn("w:hAnsi"), name)
    rfonts.set(qn("w:eastAsia"), name)


def shade_paragraph(paragraph, fill):
    ppr = paragraph._p.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    ppr.append(shd)


def shade_cell(cell, fill):
    tcpr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    tcpr.append(shd)


def add_page_number(paragraph):
    paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = paragraph.add_run("第 ")
    set_east_asia(run, BODY_FONT)
    run.font.size = Pt(9)

    run = paragraph.add_run()
    begin = OxmlElement("w:fldChar")
    begin.set(qn("w:fldCharType"), "begin")
    instr = OxmlElement("w:instrText")
    instr.set(qn("xml:space"), "preserve")
    instr.text = " PAGE "
    end = OxmlElement("w:fldChar")
    end.set(qn("w:fldCharType"), "end")
    run._r.append(begin)
    run._r.append(instr)
    run._r.append(end)

    run = paragraph.add_run(" 页")
    set_east_asia(run, BODY_FONT)
    run.font.size = Pt(9)


def add_table(doc, caption, headers, rows):
    cap = doc.add_paragraph()
    cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cap.paragraph_format.space_before = Pt(6)
    cap.paragraph_format.space_after = Pt(3)
    cap.paragraph_format.keep_with_next = True
    cap_run = cap.add_run(caption)
    set_east_asia(cap_run, HEADING_FONT)
    cap_run.font.size = Pt(10.5)
    cap_run.bold = True

    table = doc.add_table(rows=1, cols=len(headers))
    table.style = "Table Grid"
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = True

    hdr = table.rows[0]
    trpr = hdr._tr.get_or_add_trPr()
    tbl_header = OxmlElement("w:tblHeader")
    trpr.append(tbl_header)
    trpr.append(OxmlElement("w:cantSplit"))
    for i, text in enumerate(headers):
        cell = hdr.cells[i]
        cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
        shade_cell(cell, "D9E2F3")
        paragraph = cell.paragraphs[0]
        paragraph.paragraph_format.space_after = Pt(0)
        run = paragraph.add_run(text)
        set_east_asia(run, HEADING_FONT)
        run.font.size = Pt(10)
        run.bold = True

    for row in rows:
        added_row = table.add_row()
        added_row._tr.get_or_add_trPr().append(OxmlElement("w:cantSplit"))
        cells = added_row.cells
        for i, text in enumerate(row):
            cell = cells[i]
            cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
            paragraph = cell.paragraphs[0]
            paragraph.paragraph_format.space_after = Pt(0)
            run = paragraph.add_run(text)
            set_east_asia(run, BODY_FONT)
            run.font.size = Pt(9.5)

    gap = doc.add_paragraph()
    gap.paragraph_format.space_after = Pt(0)
    gap.paragraph_format.line_spacing = Pt(6)


def add_code(doc, text):
    p = doc.add_paragraph()
    p.paragraph_format.first_line_indent = None
    p.paragraph_format.left_indent = Cm(0.3)
    p.paragraph_format.space_before = Pt(3)
    p.paragraph_format.space_after = Pt(6)
    p.paragraph_format.line_spacing = Pt(12)
    shade_paragraph(p, "F2F4F7")
    lines = text.split("\n")
    for i, line in enumerate(lines):
        run = p.add_run(line)
        set_east_asia(run, CODE_FONT)
        run.font.size = Pt(8.5)
        if i != len(lines) - 1:
            run.add_break()


def add_bullets(doc, items):
    for item in items:
        p = doc.add_paragraph(style="List Bullet")
        p.paragraph_format.line_spacing = 1.35
        p.paragraph_format.space_after = Pt(2)
        run = p.add_run(item)
        set_east_asia(run, BODY_FONT)
        run.font.size = Pt(11.5)


def add_heading(doc, text, level):
    p = doc.add_heading(level=level)
    run = p.add_run(text)
    set_east_asia(run, HEADING_FONT)
    return p


def make_docx(blocks):
    doc = Document()
    doc.core_properties.title = "高校选课管理系统课程设计报告"
    doc.core_properties.subject = "数据结构课程设计"
    doc.core_properties.author = "课程设计"
    doc.core_properties.keywords = "数据结构, 选课, 哈希表, 候补队列, C11"

    section = doc.sections[0]
    section.page_width = Cm(21.0)
    section.page_height = Cm(29.7)
    section.left_margin = Cm(2.5)
    section.right_margin = Cm(2.5)
    section.top_margin = Cm(2.4)
    section.bottom_margin = Cm(2.2)
    section.different_first_page_header_footer = True

    header = section.header.paragraphs[0]
    header.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    header_run = header.add_run("数据结构课程设计 · 高校选课管理系统")
    set_east_asia(header_run, BODY_FONT)
    header_run.font.size = Pt(9)
    header_run.font.color.rgb = RGBColor(0x66, 0x66, 0x66)
    add_page_number(section.footer.paragraphs[0])

    normal = doc.styles["Normal"]
    set_style_font(normal, BODY_FONT, 12)
    normal.paragraph_format.line_spacing = 1.5
    normal.paragraph_format.space_after = Pt(3)

    heading_specs = [
        ("Heading 1", 16, (0x1F, 0x3A, 0x5F), 18, 9),
        ("Heading 2", 13.5, (0x1F, 0x3A, 0x5F), 10, 5),
        ("Heading 3", 12, (0x33, 0x41, 0x55), 7, 3),
    ]
    for name, size, color, before, after in heading_specs:
        style = doc.styles[name]
        set_style_font(style, HEADING_FONT, size, bold=True, color=color)
        style.paragraph_format.space_before = Pt(before)
        style.paragraph_format.space_after = Pt(after)
        style.paragraph_format.line_spacing = 1.15

    # Cover.
    for _ in range(3):
        doc.add_paragraph()
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run("数据结构课程设计报告")
    set_east_asia(run, HEADING_FONT)
    run.bold = True
    run.font.size = Pt(30)
    run.font.color.rgb = RGBColor(0x1F, 0x3A, 0x5F)

    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(16)
    run = p.add_run("高校选课管理系统")
    set_east_asia(run, HEADING_FONT)
    run.bold = True
    run.font.size = Pt(22)

    doc.add_paragraph()
    doc.add_paragraph()
    for label, value in COVER_FIELDS:
        p = doc.add_paragraph()
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_after = Pt(8)
        run = p.add_run(f"{label}：{value}")
        set_east_asia(run, BODY_FONT)
        run.font.size = Pt(14)

    doc.add_page_break()
    doc.add_heading("摘 要", level=1)
    p = doc.add_paragraph(ABSTRACT)
    p.paragraph_format.first_line_indent = Pt(24)
    p.paragraph_format.line_spacing = 1.6
    p = doc.add_paragraph()
    run = p.add_run("关键词：")
    set_east_asia(run, HEADING_FONT)
    run.bold = True
    run = p.add_run(KEYWORDS)
    set_east_asia(run, BODY_FONT)

    doc.add_page_break()
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run("目  录")
    set_east_asia(run, HEADING_FONT)
    run.bold = True
    run.font.size = Pt(18)
    run.font.color.rgb = RGBColor(0x1F, 0x3A, 0x5F)
    for typ, *rest in blocks:
        if typ == "h1":
            p = doc.add_paragraph()
            p.paragraph_format.line_spacing = 1.3
            p.paragraph_format.space_before = Pt(5)
            p.paragraph_format.tab_stops.add_tab_stop(
                Cm(15.8), WD_TAB_ALIGNMENT.RIGHT, WD_TAB_LEADER.DOTS)
            run = p.add_run(rest[0])
            set_east_asia(run, HEADING_FONT)
            run.font.size = Pt(11.5)
            run.bold = True
            run = p.add_run("\t" + str(PAGE_MAP.get(rest[0], "")))
            set_east_asia(run, BODY_FONT)
            run.font.size = Pt(11)
        elif typ == "h2":
            p = doc.add_paragraph()
            p.paragraph_format.left_indent = Cm(0.8)
            p.paragraph_format.line_spacing = 1.15
            p.paragraph_format.tab_stops.add_tab_stop(
                Cm(15.8), WD_TAB_ALIGNMENT.RIGHT, WD_TAB_LEADER.DOTS)
            run = p.add_run(rest[0])
            set_east_asia(run, BODY_FONT)
            run.font.size = Pt(10.5)
            run = p.add_run("\t" + str(PAGE_MAP.get(rest[0], "")))
            set_east_asia(run, BODY_FONT)
            run.font.size = Pt(10)

    for typ, *rest in blocks:
        if typ == "h1":
            doc.add_page_break()
            p = add_heading(doc, rest[0], 1)
            p.paragraph_format.keep_with_next = True
        elif typ == "h2":
            p = add_heading(doc, rest[0], 2)
            p.paragraph_format.keep_with_next = True
        elif typ == "p":
            p = doc.add_paragraph(rest[0])
            p.paragraph_format.first_line_indent = Pt(24)
            p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
        elif typ == "bullets":
            add_bullets(doc, rest[0])
        elif typ == "table":
            add_table(doc, rest[0], rest[1], rest[2])
        elif typ == "code":
            add_code(doc, rest[0])
        elif typ == "image":
            p = doc.add_paragraph()
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            run = p.add_run()
            run.add_picture(str(ROOT / "images" / rest[0]), width=Cm(16.0))
            cap = doc.add_paragraph()
            cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
            cap_run = cap.add_run(rest[1])
            set_east_asia(cap_run, BODY_FONT)
            cap_run.font.size = Pt(10)
            cap_run.italic = True

    doc.save(OUTPUT_DOCX)


def make_markdown(blocks):
    lines = [
        "# 数据结构课程设计报告",
        "",
        "## 高校选课管理系统",
        "",
        "| 项目 | 内容 |",
        "| --- | --- |",
        "| 专业 | ________________ |",
        "| 班级 | ________________ |",
        "| 姓名 | ________________ |",
        "| 学号 | ________________ |",
        "| 指导教师 | ________________ |",
        "| 完成日期 | 2026 年 12 月 20 日 |",
        "",
        "## 摘要",
        "",
        ABSTRACT,
        "",
        "**关键词：** " + KEYWORDS,
        "",
        "## 目录",
        "",
    ]
    for typ, *rest in blocks:
        if typ == "h1":
            lines.append(f"- {rest[0]} …… {PAGE_MAP.get(rest[0], '')}")
        elif typ == "h2":
            lines.append(f"  - {rest[0]} …… {PAGE_MAP.get(rest[0], '')}")
    lines += [
        "",
        "> 说明：Word 版由 `build_report.py` 生成，带有封面、页眉和页码；"
        "本 Markdown 为便于在 GitHub 上阅读的同内容源稿。",
        "",
    ]

    for typ, *rest in blocks:
        if typ == "h1":
            lines += ["", "# " + rest[0], ""]
        elif typ == "h2":
            lines += ["", "## " + rest[0], ""]
        elif typ == "p":
            lines += [rest[0], ""]
        elif typ == "bullets":
            lines += ["- " + item for item in rest[0]]
            lines.append("")
        elif typ == "table":
            caption, headers, rows = rest
            lines += ["**" + caption + "**", ""]
            lines.append("| " + " | ".join(headers) + " |")
            lines.append("| " + " | ".join(["---"] * len(headers)) + " |")
            for row in rows:
                lines.append("| " + " | ".join(row) + " |")
            lines.append("")
        elif typ == "code":
            lines += ["```text", rest[0], "```", ""]
        elif typ == "image":
            filename, caption = rest
            lines += [f"![{caption}](images/{filename})", "", f"*{caption}*", ""]

    OUTPUT_MD.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main():
    from generate_report_diagram import main as make_diagram

    make_diagram()
    blocks = content_blocks()
    if not ARCH_IMAGE.exists():
        raise SystemExit("architecture diagram missing")
    make_markdown(blocks)
    make_docx(blocks)
    print(f"DOCX: {OUTPUT_DOCX}")
    print(f"MD:   {OUTPUT_MD}")


if __name__ == "__main__":
    main()
