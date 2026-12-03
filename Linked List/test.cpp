#include <iostream>
#include <stdlib.h>
#include <time.h>
using namespace std;
struct Node//节点类型
{
    Node(int data=0):data_(data),next_(nullptr){};
    int data_;
    Node* next_;
};
class Clink
{
public:
    Clink()
    {
        head_=new Node();//给head_初始化指向头结点
    }
    ~Clink()
    {
        Node* p = head_;
        while (p != nullptr)
        {
            head_= p->next_;//head最后变为空
            delete p;
            p = head_;//不能没有上上行就直接写p=p->next;//p最后也变为空
        }
        head_=nullptr;//析构时习惯性把成员变量置空
    }
public:
    void InsertTail(int val)//链表尾插法O(n)
    {
        //先找到当前链表的末尾节点，尾节点的特征是地质域为nullptr
        Node* p=head_;
        while(p->next_!=nullptr)//找尾节点的时候才用p->next!=nullptr
        {
            p=p->next_;
        }
        //生成新节点
        Node* node=new Node(val);//用构造函数初始化，尾节点数据域为val，指针域为nullptr
        //把新节点挂在尾节点后面
        p->next_=node;
    }
    void InsertHead(int val)//链表头插法O(1)
    {
        Node *node=new Node(val);
        node->next_=head_->next_;
        head_->next_=node;
    }
    void Show()//打印链表
    {
        Node *p=head_->next_;
        while(p!=nullptr)//不找尾节点就用p不用p->next
        {
            cout<<p->data_<<" ";
            p=p->next_;
        }
        cout<<endl;
    }
//搜索O(n)
bool Find(int val)
{
    Node* p=head_->next_;
    while(p!=nullptr)
    {
        if(p->data_==val)
        {
            return true;
        }
        else{
            p=p->next_;
        }
    }
    return false;
}


void Remove(int val)
    {
        Node *q=head_;
        Node *p=head_->next_;

        while(p!=nullptr)
        {
            if(p->data_==val)
            {
                q->next_=p->next_;
                delete p;
                // return//删除一个
                //对指针p进行重置
                p=q->next_;//删除所有
            }
            else
            {
                q=p;
                p=p->next_;
            }
        }
    }
private:
    Node* head_;//指向链表的头结点(放在链表类内)
    friend void ReverseLink(Clink& link);
    friend bool GetLastKNode(Clink& link,int k,int&val);
    friend void MergeLink(Clink& link1,Clink& link2);
};

// 判断单链表是否有环：快慢指针法
bool HasCycle(Node* head)
{
    Node* slow = head;
    Node* fast = head;

    while (fast != nullptr && fast->next_ != nullptr)
    {
        slow = slow->next_;
        fast = fast->next_->next_;

        if (slow == fast)
        {
            return true;
        }
    }

    return false;
}

// 找出环入口：Floyd 判环法
Node* FindCycleEntry(Node* head)
{
    Node* slow = head;
    Node* fast = head;

    while (fast != nullptr && fast->next_ != nullptr)
    {
        slow = slow->next_;
        fast = fast->next_->next_;

        if (slow == fast)
        {
            break;
        }
    }

    // 没有环
    if (fast == nullptr || fast->next_ == nullptr)
    {
        return nullptr;
    }

    // 让 slow 从头开始，和相遇点同步前进，最终会在入口相遇
    slow = head;
    while (slow != fast)
    {
        slow = slow->next_;
        fast = fast->next_;
    }

    return slow;
}

void PrintList(Node* head)
{
    Node* p = head;
    while (p != nullptr)
    {
        cout << p->data_ << " ";
        p = p->next_;
    }
    cout << endl;
}

int main()
{
    // 1. 无环链表测试
    Node* noCycleHead = new Node(1);
    noCycleHead->next_ = new Node(2);
    noCycleHead->next_->next_ = new Node(3);
    noCycleHead->next_->next_->next_ = new Node(4);

    cout << "无环链表：" << (HasCycle(noCycleHead) ? "有环" : "无环") << endl;
    cout << "无环入口：" << (FindCycleEntry(noCycleHead) == nullptr ? "nullptr" : "不存在") << endl;

    // 2. 有环链表测试
    Node* cycleHead = new Node(10);
    Node* n2 = new Node(20);
    Node* n3 = new Node(30);
    Node* n4 = new Node(40);

    cycleHead->next_ = n2;
    n2->next_ = n3;
    n3->next_ = n4;
    n4->next_ = n2; // 形成环：20 -> 30 -> 40 -> 20

    cout << "有环链表：" << (HasCycle(cycleHead) ? "有环" : "无环") << endl;
    Node* entry = FindCycleEntry(cycleHead);
    if (entry != nullptr)
    {
        cout << "环入口数据：" << entry->data_ << endl;
    }
    else
    {
        cout << "环入口：不存在" << endl;
    }

    // 3. 另一种构造方式：直接把尾结点连接到某个节点，形成环
    Node* head = new Node(1);
    Node* a = new Node(2);
    Node* b = new Node(3);
    Node* c = new Node(4);
    head->next_ = a;
    a->next_ = b;
    b->next_ = c;
    c->next_ = b; // 3 -> 4 -> 3

    cout << "构造环后：" << (HasCycle(head) ? "有环" : "无环") << endl;
    Node* cycleEntry = FindCycleEntry(head);
    if (cycleEntry != nullptr)
    {
        cout << "环入口值：" << cycleEntry->data_ << endl;
    }

    // 释放内存：注意有环链表不能按普通方式释放，演示代码里不做彻底释放
    // 这里只是演示算法，不用在此处进行复杂的内存回收

    return 0;
}