#ifndef COURSE_SYSTEM_TYPES_H
#define COURSE_SYSTEM_TYPES_H

/*
 * 高校选课管理系统 —— 核心数据类型
 *
 * 约定：
 *   1. 本项目使用 C11，不使用 class/new/delete 等 C++ 语法。
 *   2. 学号、课程号、开课记录编号等主键保存为字符串。
 *   3. 需要写入 CSV 的字段都保存在结构体中；由明细推导的字段会标注出来。
 */

/* ---------- 字段长度与容量上限 ---------- */
#define STUDENT_ID_LEN      16   /* 学号：10 位数字，留余量 */
#define NAME_LEN            32   /* 姓名 */
#define GENDER_LEN          8
#define MAJOR_LEN           32
#define CLASS_NAME_LEN      16
#define COURSE_CODE_LEN     8    /* 课程号：C001 */
#define COURSE_NAME_LEN     64
#define COURSE_TYPE_LEN     32
#define TERM_LEN            16   /* 学期：2026-2027-1 */
#define OFFERING_ID_LEN     8    /* 开课记录编号：K001 */
#define TEACHER_NAME_LEN    32
#define RECORD_ID_LEN       8    /* 选课记录编号：X0001 */
#define QUEUE_ID_LEN        8    /* 候补排队编号：H001 */
#define TIME_STR_LEN        24   /* "2026/9/3 10:00" */

#define MAX_CODE_SET        64   /* 已修课程/先修课程集合的上限 */
#define WEEK_DAYS           7    /* 星期一到星期日 */
#define CLASS_PERIODS       12   /* 第 1 节到第 12 节 */

/* ---------- 枚举 ---------- */
typedef enum {
    SEL_COMPLETED = 0,  /* 已完成 */
    SEL_SELECTED,       /* 已选上 */
    SEL_WAITLISTED      /* 候补中 */
} SelectionStatus;

typedef enum {
    WEEKDAY_MON = 0,
    WEEKDAY_TUE,
    WEEKDAY_WED,
    WEEKDAY_THU,
    WEEKDAY_FRI,
    WEEKDAY_SAT,
    WEEKDAY_SUN
} Weekday;

/* ---------- 前置声明，解决结构体之间的相互引用 ---------- */
typedef struct Student    Student;
typedef struct Course     Course;
typedef struct Offering   Offering;
typedef struct Selection  Selection;
typedef struct WaitNode   WaitNode;
typedef struct WaitQueue  WaitQueue;

/*
 * 课程编号集合。
 * completed_courses 和 prerequisites 都用它；
 * count 就是 CSV 中“已修课程数量”“先修课程数量”字段。
 */
typedef struct {
    char codes[MAX_CODE_SET][COURSE_CODE_LEN];
    int  count;
} CodeSet;

/*
 * 学生。
 * completed_courses / earned_credits / current_credits 是可由选课明细算出的字段，
 * 在内存中保留为缓存，加载时校验并重算，避免两处数据不一致。
 * timetable 也是缓存：timetable[星期][节次-1] 指向当前学期已选上的开课记录。
 */
struct Student {
    char id[STUDENT_ID_LEN];
    char name[NAME_LEN];
    char gender[GENDER_LEN];
    char major[MAJOR_LEN];
    char class_name[CLASS_NAME_LEN];
    int  grade;                         /* 年级，如 2024 */

    int  earned_credits;                /* 已修学分（由已完成记录重算） */
    int  current_credits;               /* 本学期已选学分（由已选上记录重算） */
    CodeSet completed_courses;          /* 已修课程编号集合（缓存） */
    int  max_credits;                   /* 最大可选学分 */

    Student *hash_next;                 /* 学生哈希表的桶内链 */
    Selection *selections;              /* 该学生的选课记录链表（含已完成、已选上、候补中） */
    Offering *timetable[WEEK_DAYS][CLASS_PERIODS]; /* 本周课表，冲突检查 O(1) */
};

/*
 * 课程（课程目录）。
 * 课程不直接保存上课时间和容量，那属于具体的开课记录 Offering。
 */
struct Course {
    char code[COURSE_CODE_LEN];
    char name[COURSE_NAME_LEN];
    char type[COURSE_TYPE_LEN];
    int  credits;
    char term[TERM_LEN];                /* 开课学期，如 2026-2027-1 */
    CodeSet prerequisites;              /* 先修课程编号集合（缓存） */

    Course *hash_next;                  /* 课程哈希表的桶内链 */
};

/*
 * 开课记录（教学班）。
 * 这是学生实际选择的单位，候补队列也挂在它上面。
 * 使用单向链表保存 Offering 对象：数组扩容时不会移动 Offering，
 * 因此 Selection->offering 指针始终有效。
 */
struct Offering {
    char id[OFFERING_ID_LEN];
    Course *course;
    int  capacity;
    Weekday weekday;
    int  start_period;                  /* 1 开始，含首尾 */
    int  end_period;
    int  enrolled_count;                /* 文件中的“已选人数”，由非候补记录重算 */
    char teacher[TEACHER_NAME_LEN];
    char term[TERM_LEN];

    WaitQueue *wait_queue;              /* 该教学班的 FIFO 候补队列 */
    Offering *next;                     /* 开课记录链表 */
};

/*
 * 选课记录。
 * 一条记录只属于一个学生；status 决定它当前是历史成绩、有效选课还是候补申请。
 * grade == -1 表示没有成绩（非“已完成”记录）。
 */
struct Selection {
    char record_id[RECORD_ID_LEN];
    Student *student;
    Offering *offering;
    char select_time[TIME_STR_LEN];
    SelectionStatus status;
    int  grade;
    int  earned_credits;
    Selection *next;                    /* 学生个人选课记录链表 */
};

/*
 * 候补队列结点。
 * selection 指向对应的“候补中”选课记录，避免学号/教学班号保存两份。
 */
struct WaitNode {
    char queue_id[QUEUE_ID_LEN];
    char enqueue_time[TIME_STR_LEN];
    Selection *selection;
    WaitNode *next;
};

/*
 * 每个开课记录一个 FIFO 队列。
 * 只允许从 tail 入队、从 head 出队。
 */
struct WaitQueue {
    WaitNode *head;
    WaitNode *tail;
    int count;
};

/*
 * 学生/课程的哈希表（链地址法）。
 * buckets[i] 是一条桶内链，链上的节点分别是 Student.hash_next / Course.hash_next。
 */
typedef struct {
    Student **buckets;
    int capacity;
    int size;
} StudentTable;

typedef struct {
    Course **buckets;
    int capacity;
    int size;
} CourseTable;

#endif /* COURSE_SYSTEM_TYPES_H */
