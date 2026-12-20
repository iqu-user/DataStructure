# 文档索引

本项目每一步的实现说明都保留一份 Markdown，按顺序阅读：

1. [第 1 步：核心数据结构与模块边界](01-data-structures.md)
2. [确定版业务规则](business-rules.md)
3. [第 2 步：C 语言链地址法哈希表](02-hash-table.md)
4. [第 3 步：CSV 导入导出与启动校验](03-csv-io.md)
5. [第 4 步：基础数据管理与选课/退课](04-catalog-enrollment.md)
6. [第 5 步：候补队列、自动转班与开课记录管理](05-waitlist-offering.md)
7. [第 6 步：课表、学分统计、推荐与多级菜单](06-query-menu.md)
8. [第 7 步：最终测试、项目报告与答辩准备](07-tests-defense.md)
9. [第 8 步：Windows 桌面图形界面](08-desktop-gui.md)

最终报告（含附录 C 桌面界面增补）：[课程设计报告（Word）](course-project-report.docx) ·
[PDF](course-project-report.pdf) · [Markdown 源稿](course-project-report.md)

每一步的代码都在 `src/`，对应测试在 `tests/`；完整构建与运行方式见
[项目 README](../README.md)。
