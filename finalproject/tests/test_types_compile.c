#include "../src/types.h"

/*
 * 第 1 步只验证核心类型能作为一个整体被 C 编译器接受。
 * 不包含业务逻辑，后续会用真正的单元测试替换/扩展。
 */
int main(void)
{
    (void)sizeof(Student);
    (void)sizeof(Course);
    (void)sizeof(Offering);
    (void)sizeof(Selection);
    (void)sizeof(WaitNode);
    (void)sizeof(WaitQueue);
    (void)sizeof(StudentTable);
    (void)sizeof(CourseTable);
    return 0;
}
