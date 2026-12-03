#include <iostream>
using namespace std;
#include <stdlib.h>
#include <time.h>
#if 0
class CircleLink
{
public:
    CircleLink()
    {
        head_=new Node();
        tail_=head_;
        head_->next_=head_;
    }    
    ~CircleLink()
    {
        Node *p=head_->next_;
        while(p!=head_)
        {
            head_->next_=p->next_;
            delete p;
            p=head_->next_;
        }
        delete head_;
    }
    public:
    //尾插法
    void InsertTail(int val)
    {
        Node *node=new Node(val);
        node->next_=tail_->next_;//node->next_=head_;
        tail_->next_=node;
        tail_=node;//更新tail指针指向新的尾节点
    }
    //头插法
    void InsertHead(int val)
    {
        Node *node=new Node(val);
        node->next_=head_->next_;
        head_->next_=node;
        if(node->next_==head_)
        {
            tail_=node;
        }
    }
    void Remove(int val)
    {
        Node* q=head_;
        Node* p=head_->next_;
        while(p!=head_)
        {
            if(p->data_==val)
            {
                //找到删除节点
                q->next_=p->next_;
                delete p;
                if(q->next_==head_)
                {
                    tail_=q;
                }
                return;
            }
            else{
                q=p;
                p=p->next_;
            }
        }
    }
    bool Find(int val)const
    {
        Node* p=head_->next_;
        while(p!=head_)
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
    void Show()const{
        Node *p=head_->next_;
        while(p!=head_)
        {
            cout<<p->data_<<" ";
            p=p->next_;
        }
        cout<<endl;
    }
private:
    struct Node
    {
        Node(int data=0):data_(data),next_(nullptr){}
        int data_;
        Node *next_;
    };
    Node* head_;
    Node *tail_;
};  
#endif
struct Node
{
    Node(int data=0):data_(data),next_(nullptr){}
    int data_;
    Node *next_;
};
void Joseph(Node *head,int k,int m)
    {
        Node *p=head;
        Node *q=head;

        while(q->next_!=head)
        {
            q=q->next_;//让q开始的时候在尾节点
        }
        //从第k个人开始报数
        for(int i=1;i<k;i++)//与出题风格保持一致，没有头结点
        {
            q=p;
            p=p->next_;
        }

        for(;;)
        {
            for(int i=1;i<m;i++)//第一个人报1了，i从1开始
            {
                q=p;
                p=p->next_;
            }
            //删除p指向的节点
            cout<<p->data_<<" ";
            if(q==p)
            {
                delete p;
                break;
            }
            q->next_=p->next_;
            delete p;
            p=q->next_;

                }    
    }
int main()
{
    Node *head=new Node(1);
    Node *n2=new Node(2);
    Node *n3=new Node(3);
    Node *n4=new Node(4);
    Node *n5=new Node(5);
    Node *n6=new Node(6);
    Node *n7=new Node(7);
    Node *n8=new Node(8);

    head->next_=n2;
    n2->next_=n3;
    n3->next_=n4;
    n4->next_=n5;
    n5->next_=n6;
    n6->next_=n7;
    n7->next_=n8;
    n8->next_=head;

    Joseph(head,1,1);
}


#if 0
int main()
{
    srand(time(0));
    CircleLink clink;
    for(int i=0;i<10;i++)
    {
        clink.InsertTail(rand()%100);
    }
    clink.InsertTail(200);
    clink.InsertHead(100);
    clink.Remove(100);
    clink.Show();

}
#endif