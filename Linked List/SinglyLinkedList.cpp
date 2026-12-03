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


//单链表逆序
void ReverseLink(Clink &link)
{
    Node* p=link.head_->next_;//p指向第一个节点
    if(p==nullptr)
    {
        return;
    }
    link.head_->next_=nullptr;//链表头结点的地质域置空
    while(p!=nullptr)
    {
        Node *q=p->next_;//让q一直是p的下一个
        p->next_=link.head_->next_;//头插法
        link.head_->next_=p;
        p=q;
    }
}
//求单链表倒数第k个节点
bool GetLastKNode(Clink& link,int k,int&val)
{
    Node *head=link.head_;
    Node *pre=head;
    Node *p=head;

    if(k<1)
    {
        return false;
    }
    for(int i=0;i<k;i++)
    {
        p=p->next_;
        if(p==nullptr)
        {
            return false;
        }
    }
    //此时pre在头结点，p在正数第k个节点
    while(p!=nullptr)
    {
        pre=pre->next_;
        p=p->next_;
    }
    val=pre->data_;
    return true;

}
//合并两个有序单链表
void MergeLink(Clink& link1,Clink& link2)
{
    Node *p=link1.head_->next_;
    Node *q=link2.head_->next_;
    Node *last=link1.head_;
    link2.head_->next_=nullptr;//链表2的头结点置空，让数据挂在链表1里

    while(p!=nullptr&&q!=nullptr)
    {
        if(p->data_<q->data_)
        {
            last->next_=p;
            p=p->next_;
            last=last->next_;
        }
        else{
            last->next_=q;
            q=q->next_;
            last=last->next_;
        }
    }
    if(p!=nullptr)
    {
        last->next_=p;
    }
    else
    {
        last->next_=q;
    }
}
bool IsLinkHasCircle(Node *head,int &val)
{
    Node *fast=head;
    Node *slow=head;
    while(fast!=nullptr&&fast->next_!=nullptr)//注意两个都不为空,没有必要再判断slow是否为空
    {
        slow=slow->next_;
        fast=fast->next_->next_;

        if(slow==fast)
        {   //x+(n+1)y+na)=2(x+y)
            // na=x+(1-n)y
            // x+y=n(a+y)
            //让其中一个去头结点，那么二指针必定能在入口处第二次相遇


            fast=head;
            while(fast!=slow)
            {
                slow=slow->next_;
                fast=fast->next_;
            }
            val=slow->data_;
            //二人初次相遇，存在环
            return true;
        }
    }
    return false;
}
bool IsLinkHasMerge(Node *head1,Node *head2,int&val)
{
    int cnt1=0,cnt2=0;
    Node *p=head1->next_;
    Node *q=head2->next_;

    while(p!=nullptr)
    {
        cnt1++;
        p=p->next_;
    }
    while(q!=nullptr)
    {
        cnt2++;
        q=q->next_;
    }

    p=head1;
    q=head2;
    if(cnt1>cnt2)
    {
        int offset=cnt1-cnt2;
        while(offset-->0)
        {
            p=p->next_;
        }
    }
    else{
        int offset=cnt1-cnt2;
        while(offset-->0)
        {
            q=q->next_;
        }
    }
    while(p!=nullptr&&q!=nullptr)
    {
        if(p==q)
        {
            val=p->data_;
            return true;
        }
        p=p->next_;
        q=q->next_;
    }
    return false;
}

int main()
{
    Node head1;
    Node n1(25),n2(67),n3(32),n4(18);
    head1.next_=&n1;
    n1.next_=&n2;
    n2.next_=&n3;
    n3.next_=&n4;
    Node head2;
    Node n5(31);
    head2.next_=&n5;
    n5.next_=&n3;

    int val;
    if(IsLinkHasMerge(&head1,&head2,val))
    {
        cout<<"链表相交，相交节点是:"<<val<<endl;
    }
    system("pause");
}

#if 0
int main()
{
    Node head;
    Node n1(25),n2(67),n3(32),n4(18);
    head.next_=&n1;
    n1.next_=&n2;
    n2.next_=&n3;
    n3.next_=&n4;
    n4.next_=&n2;
    int val;
    if(IsLinkHasCircle(&head,val))
    {
        cout<<"入口存在环，环的入口节点是"<<val<<endl;
    }
        
}
#endif
#if 0
int main()
{
    int arr[]={25,37,52,78,88,92,98,108};
    int brr[]={13,23,40,56,62,77,109};
    Clink link1;
    Clink link2;

    for(int v:arr)
    {
        link1.InsertTail(v);
    }
    for(int v:brr)
    {
        link2.InsertTail(v);
    }
    link1.Show();
    link2.Show();
    MergeLink(link1,link2);
    link1.Show();
}
#endif

#if 0
int main()
{
    Clink link;
    srand(time(0));
    for(int i=0;i<10;i++)
    {
        int val=rand()%100;
        link.InsertHead(val);

    }
    link.Show();
    ReverseLink(link);
    link.Show();

    int kval;
    int k=0;
    if(GetLastKNode(link,k,kval))
    {
        cout<<"倒数第"<<k<<"个节点的值"<<kval<<endl;
    }
}
#endif

#if 0
int main()
{
    Clink link;
    srand(time(0));
    for(int i=0;i<10;i++)
    {
        int val=rand()%100;
        link.InsertHead(val);
        cout<<val<<" ";
    }
    cout<<endl;

    link.InsertTail(200);
    link.InsertTail(200);
    link.Show();
    link.Remove(200);
    link.Show();

    system("pause");
}
#endif