#include <iostream>
using namespace std;

//红黑树代码

template<typename T>
class RBTree
{
public:
    RBTree():root_(nullptr){}

    //插入操作
    void insert(const T &val)
    {
        if(root_==nullptr)
        {
            root_=new Node(val);
            return;
        }

        Node *parent=nullptr;
        Node *cur=root_;
        while(cur!=nullptr)
        {
            if(cur->data_>val)
            {
                parent=cur;
                cur=cur->left_;
            }
            else if(cur->data_<val)
            {
                parent =cur;
                cur=cur->right_;
            }
            else
            {
                return;
            }
        }
        //设置当前节点的parent和颜色
        Node *node=new Node(val,parent,nullptr,nullptr,RED);
        if((parent->data_>val))
        {
            parent->left_=node;
        }
        else
        {
            parent->right_=node;
        }
        //如果新插入的红色节点，父节点也是红色，不满足红黑树的性质，进行插入调整操作
        if(RED==color(parent))
        {
            fixAfterInsert(node);
        }
    }
    //删除操作
    void remove(const T &val)
    {
        if(root_==nullptr)
        {
            return;
        }
        Node *cur=root_;
        while(cur!=nullptr)
        {
            if(cur->data_>val)
            {
                cur=cur->left_;
            }
            else if(cur->data_<val)
            {
                cur=cur->right_;
            }
            else 
            {
                break;
            }
        }
        //没找到val，返回
        if(cur==nullptr)
        {
            return ;
        }

        //删除前驱节点  情况3
        if(cur->left_!=nullptr&&cur->right_!=nullptr)
        {
            Node *pre=cur->left_;
            while(pre->right_!=nullptr)
            {
                pre=pre->right_;
            }
            cur->data_=pre->data_;
            cur=pre;//cur指向前驱结点，方便下面情况123一起操作
        }

        //删除cur指向的节点，情况1和情况2
        Node *child=cur->left_;
        if(child=nullptr)
        {
            child=cur->right_;//如果cur的左右孩子都是空的话，那么child就指向空
        }
        //left right parent要改
        if(child!=nullptr)
        {
            child->parent_=cur->parent_;
            if(cur->parent_==nullptr)
            {
                root_=child;
            }
            else
            {
                if(cur->parent_->left_==cur)
                {
                    cur->parent_->left_=child;
                }
                else
                {
                    cur->parent_->right_=child;
                }
            }
            Color c=color(cur);
            delete cur;
            if(c==BLACK)//删除的是黑色节点，要进行删除调整操作
            {
                fixAfterRemove(child);
            }
        }
        else
        {
            //child==nullptr
            if(cur->parent_==nullptr)
            {
                delete cur;
                root_=nullptr;
                return;
            }
            else
            {
                //删除的cur就是叶子节点了
                if(color(cur)==BLACK)
                {
                    fixAfterRemove(cur);
                }
                if(cur->parent_->left_==cur)
                {
                    cur->parent_->left_=nullptr;
                }
                else
                {
                    cur->parent_->right_=nullptr;
                }

                delete cur;
            }
        }

    }

    private:

    //节点的颜色
    enum Color
    {
        BLACK,
        RED
    };
    //节点的颜色
    struct Node
    {
        Node(T data=T(),Node *parent=nullptr,
            Node *left=nullptr,Node *right=nullptr,
            Color color=BLACK)
            :data_(data)
            ,left_(left)
            ,right_(right)
            ,parent_(parent)
            ,color_(color)
            {}
        T data_;
        Node *left_;
        Node *right_;
        Node *parent_;//指向当前节点的父节点
        Color color_;//节点的颜色
    };

    //返回节点的颜色
    Color color(Node *node)
    {
        return node==nullptr?BLACK:node->color_;
    }
    //设置节点颜色
    void setColor(Node *node,Color color)
    {   
        node->color_=color;
    }
    //返回节点的左孩子
    Node *left(Node *node){return node->left_;}
    //返回节点的右孩子
    Node *right(Node *node){return node->right_;}
    //返回节点的父亲
    Node *parent(Node *node){return node->parent_;}
    
    //左旋转
    void leftRotate(Node *node)//非递归的写的要左旋转比递归更多
    {
        Node *child=node->right_;
//相比AVL增加了改一下根节点的父母和现在的新的根节点的父母的孩子域
        child->parent_=node->parent_;
        if(node->parent_==nullptr)//根节点父母的孩子域
        {
            //node本身就是root节点
            root_=child;
        }
        else
        {
            if(node->parent_->left_==node)
            {
                //node原来在父节点的左孩子
                node->parent_->left_=child;
            }
            else
            {
                //node原来在父节点的右孩子
                node->parent_->right_=child;
            }
        }
//2node的右孩子域和child左孩子的父母域
        node->right_=child->left_;
        if(child->left_!=nullptr)
        {
            child->left_->parent_=node;
        }
//3
        child->left_=node;
        node->parent_=child;
    
    }
    //右旋转
    void rightRotate(Node *node)
    {
        Node *child=node->left_;
        child->parent_=node->parent_;
        if(node->parent_==nullptr)
        {
            //node原来就是根节点
            root_=child;
        }
        else
        {
            if(node->parent_->left_==node)
            {
                //node在父节点的左边
                node->parent_->left_=child;
            }
            else
            {
                //node在父节点的右边
                node->parent_->right_=child;
            }
        }
        if(child->right_!=nullptr)
        {
            child->right_->parent_=node;
        }
        child->right_=node;
        node->parent_=child;
    }
    
    //红黑树插入调整操作
    void fixAfterInsert(Node *node)
    {   
        //如果当前红色节点的父节点也是红色，继续调整
        while(color(parent(node))==RED)//极端情况下，如果向上一直到根节点，那么根节点的parent为空，空的颜色为黑色，那么也是会跳出来的
        {
            if(left(parent(parent(node)))==parent(node))
            {
                //插入的节点在左子树当中
                Node *uncle=right(parent(parent(node)));
                if(RED==color(uncle))//情况1
                {
                    setColor(parent(node),BLACK);
                    setColor(uncle,BLACK);
                    setColor(parent(parent(node)),RED);
                    node=parent(parent(node));//继续调整,把爷爷节点返回过去，继续向上判断
                }
                else//叔叔是黑色的 
                {
                    //先处理情况3
                    if(right(parent(node))==node)
                    {   
                        node=parent(node);
                        leftRotate(node);
                    }
                    //统一处理情况2

                    setColor(parent(node),BLACK);
                    setColor(parent(parent(node)),RED);
                    rightRotate(parent(parent(node)));
                    break;//调整已经完成,因为右旋转后爷爷节点是黑色的，所以不用再往上调整了
                }


            }
            else
            {
                //插入的节点的右子树
                Node *uncle=left(parent(parent(node)));
                if(RED==color(uncle))//情况1
                {
                    setColor(parent(node),BLACK);
                    setColor(uncle,BLACK);
                    setColor(parent(parent(node)),RED);
                    node=parent(parent(node));//继续调整,把爷爷节点返回过去，继续向上判断
                }
                else//叔叔是黑色的 
                {
                    //先处理情况3
                    if(left(parent(node))==node)
                    {   
                        node=parent(node);
                        rightRotate(node);
                    }
                    //统一处理情况2

                    setColor(parent(node),BLACK);
                    setColor(parent(parent(node)),RED);
                    leftRotate(parent(parent(node)));
                    break;//调整已经完成,因为右旋转后爷爷节点是黑色的，所以不用再往上调整了
                }
            }
            setColor(root_,BLACK);
        }

        //此处强制root为黑色节点
        setColor(root_,BLACK);

    }
    //红黑树的删除调整操作,从代码可以看出来最多旋转3次
    void fixAfterRemove(Node *node)
    {
        while(node!=root_&&color(node)==BLACK)//情况3会把node向上移
        {
            if(left(parent(node))==node)
            {
                //删除的黑色节点在左子树
                Node *brother=right(parent(node));
                if(color(brother)==RED)//情况4
                {
                    setColor(parent(node),RED);
                    setColor(brother,BLACK);
                    leftRotate(parent(node));
                    brother=right(parent(node));//更新brother
                }

                if(color(left(brother))==BLACK&&color(right(brother))==BLACK)//情况3
                {
                    setColor(brother,RED);
                    node=parent(node);
                    //接下来，如果node是红色，那么跳出，如果不是红色，就继续while循环
                }
                else
                {
                    if(color(right(brother))!=RED)//情况2
                    {
                        setColor(brother,RED);
                        setColor(left(brother),BLACK);
                        rightRotate(brother);
                        brother=right(parent(node));//更新brother
                    }

                    //归结到情况1
                    setColor(brother,color(parent(node)));
                    setColor(parent(node),BLACK);
                    setColor(right(brother),BLACK);
                    leftRotate(parent(node));
                    break;
                }
            }
            else
            {
                //删除的黑色节点在右子树
                Node *brother=left(parent(node));
                if(color(brother)==RED)//情况4
                {
                    setColor(parent(node),RED);
                    setColor(brother,BLACK);
                    rightRotate(parent(node));
                    brother=left(parent(node));//更新brother
                }

                if(color(left(brother))==BLACK&&color(right(brother))==BLACK)//情况3
                {
                    setColor(brother,RED);
                    node=parent(node);
                    //接下来，如果node是红色，那么跳出，如果不是红色，就继续while循环
                }
                else
                {
                    if(color(left(brother))!=RED)//情况2
                    {
                        setColor(brother,RED);
                        setColor(right(brother),BLACK);
                        leftRotate(brother);
                        brother=left(parent(node));//更新brother
                    }

                    //归结到情况1
                    setColor(brother,color(parent(node)));
                    setColor(parent(node),BLACK);
                    setColor(left(brother),BLACK);
                    rightRotate(parent(node));
                    break;
                }
            }
        }

        //如果发现node指向的节点是红色,直接涂成黑色，调整结束
        setColor(node,BLACK);
    }
    
    Node *root_;//指向红黑树的根节点

};



int main()
{
    RBTree<int>rb;
    for(int i=1;i<=10;i++)
    {
        rb.insert(i);
    }

    rb.remove(9);
    rb.remove(10);
    rb.remove(5);
    rb.remove(3);
    return 0;
}