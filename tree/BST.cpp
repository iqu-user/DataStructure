#include <iostream>
#include <stack>
#include <queue>
#include <functional>
#include <vector>
#include<cmath>
#include <string>
using namespace std;
//BST树的特征：1.若左子树不为空，则左子树上所有节点的值小于他的根节点的值
//2.若右子树不为空，则右子树上所有的节点的值均大于他的根节点的值
//3.左右子树也分别满足二叉搜索树的性质




//BST树的插入
//如果BST为空，那么root指向新生成的节点
//如果不为空，从根节点开始比较，找到合适的位置，生成新的节点，并把节点的地址写入父节点相应的地质域当中

//BST树的删除
//1.没有孩子的节点，父节点的地质域置为nullptr
//2.有一个孩子，孩子写入父节点的地质域
//3.删除的节点有两个孩子
//那么：找待删除节点的前驱结点（或者后继结点），用前驱结点或
//后继结点把带删除节点覆盖掉，然后直接删除前驱或者猴急节点就可以了

//前驱结点，当前节点左子树中值最大的节点
//后继结点，当前节点右子树中最小的节点



template<typename T,typename Comp=less<T>>
class BSTree
{
public:
    BSTree(Comp comp=Comp())//初始化根节点和函数对象+lambo
    :root_(nullptr)
    ,comp_(comp)
    {}
    ~BSTree()//层序遍历思想释放BST树所有资源
    {   //层序遍历，把每个节点和他的左右孩子放入队列中，因为是广度优先遍历所以是队列
        if(root_!=nullptr)
        {
            queue<Node *>s;
            s.push(root_);
            while(!s.empty())
            {
                Node *front=s.front();
                s.pop();

                if(front->left_!=nullptr)
                {
                    s.push(front->left_);
                }
                if(front->right_!=nullptr)
                {
                    s.push(front->right_);
                }
                delete front; 
            }
        }
    }
    void n_insert(const T &val)//BST非递归插入操作
    {
        //若树为空，生成根节点
        if(root_==nullptr)
        {
            root_=new Node(val);
            return;
        }
        //搜索合适的插入位置，记录父节点的位置
        Node *parent=nullptr;
        Node *cur=root_;
        while(cur!=nullptr)
        {
            //if(cur->data_>val)
            if(cur->data_==val)
            {
                return;
            }
            //else if(cur->data_<val)
            else if(comp_(cur->data_,val))
            {
                parent=cur;
                cur=cur->right_;
            }
            else 
            {
                parent=cur;
                cur=cur->left_;
            }
            
        }
        if(val < parent->data_)
        {
            parent ->left_=new Node(val);
        }
        else 
        {
            parent->right_=new Node(val);
        }
    }
    void insert(const T &val)//非递归插入操作
    {
        root_=insert(root_,val);
    }
    void n_remove(const T &val)//非递归删除操作
    {
        if(root_==nullptr)//如果树是空的,直接返回
        {
            return ;

        }
        //搜索待删除节点
        Node *parent=nullptr;
        Node *cur=root_;
        while(cur!=nullptr)
        {
            if(cur->data_==val)
            {
                break;
            }
            else if(comp_(cur->data_,val))//小于
            {
                parent =cur;
                cur=cur->right_;

            }
            else //大于
            {
                parent=cur;
                cur=cur->left_;
            }
        }
        
        //开始判断三种情况
        if(cur==nullptr)//表示未找到当前节点
        {
            return ;
        }
        if(cur->left_!=nullptr&&cur->right_!=nullptr)
        {
            //找前驱结点,左子树中的最大值
            parent=cur;//记录父节点
            Node *pre=cur->left_;
            while(pre->right_!=nullptr)
            {
                parent=pre;//更新父节点
                pre=pre->right_;
            }//出来后pre就是前驱结点
            cur->data_=pre->data_;
            cur=pre;//让cur指向前驱结点,cur现在指向的我们待会要进行删除操作,转化成情况1或2

        }
        //cur指向删除节点,parent指向其父节点,统一处理情况1或2
        Node *child=cur->left_;
        if(child==nullptr)
        {
            child=cur->right_;//经历了情况3，那么这句话一定为空。但我们要考虑不是情况3的情况，right是有可能不为空的

        }//child指向孩子

        //处理父节点的地址域,把待删除节点的孩子(nullptr或者不空,写入父节点相应的地质域中)
        if(parent==nullptr)//表示删除的是根节点
        {
            root_=child;
        }
       else
       {
        if(parent->left_==cur)
        {
            parent->left_=child;
        }
        else 
        {
            parent->right_=child;
        }
       }

        delete cur;//删除当前节点
    }
    void remove(const T &val)//递归删除操作
    {
        root_=remove(root_,val);//remove返回的是孩子节点。万一删除的值就是root，那么我们要把root指向他的孩子
    }
    bool n_query(const T &val)//非递归查询操作
    {
        Node *cur=root_;
        while(cur!=nullptr)
        {
            if(cur->data_==val)
            {
                return true;
            }
            else if(comp_(cur->data_,val))
            {
                cur=cur->right_;
            }
            else 
            {
                cur=cur->left_;
            }
        }
        return false;
    }
    bool query(const T &val)//递归查询操作
    {
        return nullptr!=query(root_,val);//找到返回true，找不到返回空(内层query返回指针,看这个指针是不是空)
    }
    
    //前中后序遍历是深度遍历，非递归借用栈
    void preOrder()//递归前序遍历操作
    {
        cout<<"(递归前序遍历)";
        preOrder(root_);
        cout<<endl;
    }
    void n_preOrder()//非递归前序遍历VLR后入栈的先访问，先入栈的后访问
    {
        cout<<"非递归前序遍历";
        if(root_==nullptr)
        {
            return;
        }
        stack<Node *>s;
        s.push(root_);
        while(!s.empty())//先把top出栈，然后把top的右左子树分别入栈。然后更新top为栈顶的指针(上次有左子树或者同时有左右子树就更新为左子树，没有的话才是右子树)，（左）子树出栈,继续操作
        {
            Node *top=s.top();//top每次更新为栈顶指针
            s.pop();

            cout<<top->data_<<" ";//V
            if(top->right_!=nullptr)
            {
                s.push(top->right_);//R,先把右子树入栈，右子树后出
            }
            if(top->left_!=nullptr)
            {
                s.push(top->left_);//L，再把左子树入栈，左子树的先出
            }
        }
        cout<<endl;
    }
    void inOrder()//递归中序遍历操作
    {
        cout<<"(递归中序遍历)";
        inOrder(root_);
        cout<<endl;
    }
    void n_inOrder()//非递归中序遍历
    {
        cout<<"非递归中序遍历";
        if(root_==nullptr)
        {
            return ;
        }
        stack<Node*>s;
        Node *cur=root_;
        /* while(cur!=nullptr)
        {
            s.push(cur);
            cur=cur->left_;//根节点的一直向左走到空,这个路上所有的节点入栈
        }
        while(!s.empty())
        {
            Node*top=s.top();
            s.pop();
            cout<<top->data_<<" ";
            //  输出完V就要向右走了，对于V的右节点，依然要看他的左边有没有节点
            cur=top->right_;
            while(cur!=nullptr)//如果左边有节点，我们就入栈一直入到最左下角，等下一次while循环的时候输出栈顶的最后一个左节点，重复上述操作
            {
                s.push(cur);
                cur=cur->left_;
            }
        }更新为下面的代码 */
        while(!s.empty()||cur!=nullptr)//cur为空的意义是现在到了左子树的最左下角
        {   if(cur!=nullptr)//输出完中间节点后，转到了右孩子(cur)，重新开始走左子树的左下角;刚开始的时候根节点也是走这个if的
            {
                s.push(cur);
                cur=cur->left_;
            }
            else//cur为空，说明到可以输出的中间节点了，直接输出，然后找右孩子;每输出一次根节点，就要按中序遍历的规则走一遍
            {
            Node*top=s.top();
            s.pop();
            cout<<top->data_<<" ";
            cur=top->right_;
        }
        } 

         cout<<endl; 
    }
    void n_postOrder()//非递归后序遍历
    {   //LRV倒过来就是VRL，参考先序遍历,先让左子树入栈左子树后出，再让右子树入栈右子树先出
        //只不过每次出栈的时候不直接输出了，而是先送到第二个栈，然后最后统一输出
        cout<<"非递归后序遍历";
        if(root_==nullptr)
        {
            return ;
        }
        stack<Node *>s1;
        stack<Node *>s2;
        s1.push(root_);
        while(!s1.empty())
        {
            Node *top=s1.top();
            s1.pop();
            s2.push(top);//V
            if(top->left_!=nullptr)
            {
                s1.push(top->left_);//L
            }
            if(top->right_!=nullptr)
            {
                s1.push(top->right_);//R
            }
        }
        while(!s2.empty())
        {
            cout<<s2.top()->data_<<" ";
            s2.pop();
        }
        cout<<endl;
    }
    void postOrder()//递归后序遍历操作
    {
        cout<<"(递归后序遍历)";
        postOrder(root_);
        cout<<endl;
    }
    //层序遍历是广度遍历，非递归借用队列
    void levelOrder()//递归层序遍历操作
    {
        cout<<"递归层序遍历";
        int h=high();//树的层数
        for(int i=0;i<h;i++)
        {
            levelOrder(root_,i);//递归调用树的层数次
        }
        cout<<endl;
    }
    void n_levelOrder()//非递归层序便利操作
    {//队列队尾加的比队头出的快，到最后队头是树叶的时候才队尾才不加东西
        cout<<"非递归层序遍历";
        if(root_==nullptr)
        {
            return ;
        }
        queue<Node *>que;
        que.push(root_);
        while(!que.empty())
        {
            Node *front=que.front();
            que.pop();
            cout<<front->data_<<" ";
            if(front->left_!=nullptr)
            {
                que.push(front->left_);

            }
            if(front->right_!=nullptr)
            {
                que.push(front->right_);
            }
        }
        cout<<endl;
    }
    int high()//递归实现求二叉树层数，求以node为根节点的字数的高度并返回高度值
    {
        return high(root_);
    }
    int number()//递归求二叉树节点个数的视线，求以node为根节点的树的节点总数并返回
    {
        return number(root_);
    }
    void findValues(vector<T> &vec,int i,int j)//求满足区间的元素值
    {
        //注意到中序遍历是树中所有元素升序的表达
        findValues(root_,vec,i,j);
    }
    bool isBSTree()
    {
        Node *node=nullptr;//利用中序遍历的性质来判断
        return isBSTree(root_,node);
    }

    bool isChildTree(BSTree<T,Comp> &child)//判断是否是子树，实际上这个算法是在判断是不是子结构
    {
        if(child.root_==nullptr)
        {
            return true;
        }
        Node *cur=root_;
        while(cur!=nullptr)
        {
            if(cur->data_==child.root_->data_)
            {
                break;
            }
            else if(comp_(cur->data_,child.root_->data_))
            {
                cur=cur->right_;
            }
            else
            {
                cur=cur->left_;
            }
        }
            return isChildTree(cur,child.root_);
    }
    int getLCA(int val1,int val2)//最近公共祖先节点,这里默认这两个节点值是在树上的
    {
        Node *node=getLCA(root_,val1,val2);
        if(node==nullptr)//如果返回为空，那么说明没有公共祖先节点
        {
            throw "no LCA!";
        }
        else
        {
            return node->data_;
        }
    }
    void mirror01()//镜像反转问题
    {
        mirror01(root_);
    }
    bool mirror02()//镜像对称问题,判断是否对称
    {
        if(root_==nullptr)
            return true;
        return mirror02(root_->left_,root_->right_);
    }
    void rebuild(int pre[],int i,int j,int in[],int m,int n)//根据中序遍历和前序遍历序列重建二叉树
    {
        root_=_rebuild(pre,i,j,in,m,n);
    }
    bool isBalance()//判断平衡树
    {   
        int l=0;
        bool flag=true;
        isBalance02(root_,l,flag);
        return flag;
    }

    public:
    struct Node
    {   
        Node(T data=T())//T()是零构造
            :data_(data)
            ,left_(nullptr)
            ,right_(nullptr)
        {}
        T data_;
        Node *left_;//左孩子
        Node *right_;//右孩子
    };
    
    void preOrder(Node *node)
    {
        if(node!=nullptr)
        {
            cout<<node->data_<<" ";
            preOrder(node->left_);
            preOrder(node->right_);
        }
    }
    void inOrder(Node *node)
    {
        if(node!=nullptr)
        {
            inOrder(node->left_);
            cout<<node->data_<<" ";
            inOrder(node->right_);
        }
    }
    void postOrder(Node *node)
    {
        if(node!=nullptr)
        {
            postOrder(node->left_);
            postOrder(node->right_);
            cout<<node->data_<<" ";
        }
    }
    void levelOrder(Node *node,int i)//i表示距离目标层数还有多少层，当i为0时说明到了，此时可以输出了
    {
        if(node==nullptr)
            return;
        if(i==0)//只打印特定的层数，即传过来的i，第i层
        {
            cout<<node->data_<<" ";
            return ;
        }
        levelOrder(node->left_,i-1);
        levelOrder(node->right_,i-1);
    }
    int high(Node *node)
    {
        if(node==nullptr)
        {
            return 0;
        }
        int left=high(node->left_);//L
        int right=high(node->right_);//r
        return left>right?left+1:right+1;//v相当于后序遍历了,只不过把输出改为了这一行
    }
    int number(Node *node)
    {
        if(node==nullptr)
            return 0;
        int left=number(node->left_);//L
        int right=number(node->right_);//R
        return left+right+1;//V也相当于后序遍历了

    }
    Node* insert(Node *node,const T &val)
    {
        if(node==nullptr)//递归结束，找到插入val的位置，生成新节点并返回其节点位置
        {
            return new Node(val);
        }

        if(node->data_==val)
        {
            return node;
        }
        else if(comp_(node->data_,val))
        {
            node->right_=insert(node->right_,val);//因为要把插入节点写进父节点的地质域，所以插入操作的返回值类型是Node *
            //不过这样写的话，不只是把插入节点写入了父节点，在到达插入位置之前还重复地把原来的节点的地质域都写了一下
        }
        else
        {
            node->left_=insert(node->left_,val);
        }
        return node;//如果执行了向右走或向左走的代码，就会把原来的node返回，
        //比如3的右孩子是6，要插入4，那么把6返回到3的右指针域，这样不会改变指针，3的右指针域本来就是6
         
    }
    Node *query(Node *node,const T &val)
    {
        if(node==nullptr)
            return nullptr;
        if(node->data_==val)
        {
            return node;
        }
        else if(comp_(node->data_,val))
        {
            return query(node->right_,val);
        }
        else 
        {
            return quety(node->left_,val);
        }
    
    }
    Node *remove(Node *node,const T &val)
    {
        if(node==nullptr)
            return nullptr;
        if(node->data_==val)//找到待删除节点
        {
            //情况3
            if(node->left_!=nullptr&&node->right_!=nullptr)
            {   //接下来找前驱节点
                Node *pre=node->left_;
                while(pre->right_!=nullptr)
                {
                    pre=pre->right_;
                }
                //用前驱结点的值覆盖掉当前节点的值，然后删除前驱结点
                node->data_=pre->data_;
                //通过递归直接删除前驱结点
                node->left_=remove(node->left_,pre->data_);
            }
            //情况1和情况2
            else 
            {
                if(node->left_!=nullptr)
                {
                    Node *left_=node->left_;
                    delete node;
                    return left;//左孩子不为空，那么记录他的左孩子，把他删掉后再把他的左孩子放到他父亲的地质域当中
                }
                else if(node->right_!=nullptr)
                {
                    //删除节点以后，把非空的右孩子返回，回溯时更新其父节点地质域
                    Node *right=node->right_;
                    delete node;
                    return right;
                }
                else//删除的是没有孩子的节点，叶子节点，给父节点的地质域返回一个空就行 
                {
                    delete node;
                    return nullptr;
                }
            }


        }
        else if(comp_(node->data_,val))
        {
            node->right_=remove(node->right,val);
        }
        else
        {
            node->left_=remove(node->left_,val);
        }
        return node;//除了找到删除节点的if，其他的用法都和递归insert一样
    }
    void findValues(Node *node,vector<T>&vec,int i,int j)
    {//中序遍历找符合条件的存进vec里面
        if(node!=nullptr)
        {   //在当前节点的左子树中搜索,如果当前节点小于等于i了，那么就不用往他的左子树搜索了
            if(node->data_>i)//加了判断条件可以提高效率
            {
                findValues(node->left_,vec,i,j);
            }
            if(node->data_>=i&&node->data_<=j)
            {
                vec.push_back(node->data_);//存储满足区间元素的值
            }
            //在当前节点的右子树中搜索,如果当前节点已经大于等于j了，那么就不用往他的右子树搜索了
            if(node->data_>j)
            {
            findValues(node->right_,vec,i,j);
            }
        }
    }
    /* bool isBSTree(Node *node)//只能局部判断树是不是。当右子树出现比根节点更大的节点但这个节点不是根节点的右孩子的时候，判断不出来flase
    {
        if(node==nullptr)
        {
            return true;
        }
        //V
        if(node->left_!=nullptr&&comp_(node->data_,node->left_->data_))
        {
            return false;
        }
        if(node->right_!=nullptr&&comp_(node->right_->data_,node->data_))
        {
            return false;
        }
        if(!isBSTree(node->left_))//L判断当前节点的左子树
        {
            return false;
        }
        return isBSTree(node->right_);//R判断当前节点的右子树
    } */
   bool isBSTree(Node *node,Node *&pre)//不传引用可以改指针指向的数据，但不能再函数中改变指针的指向
   {
    if(node==nullptr)
    {
        return true;
    }
    if(!isBSTree(node->left_,pre))
    {
        return false;   
    }//L
    if(pre!=nullptr)
    {
        if(comp_(node->data_,pre->data_))//主要判断使递归提早结束的条件->小于
        {
            return false;
        }
    }
    pre=node;//更新中序便利的前驱节点
    return isBSTree(node->right_,pre);//R
   }
   bool isChildTree(Node *father,Node *child)
   {//按照前序遍历来判断
    if(father==nullptr&&child == nullptr)
    {
        return true;
    }
    if(father == nullptr)//子树还没为空，father就为空了，说明不是子树
    {
        return false;
    }
    //判断值不相同
    if(father->data_!=child->data_)//V
    {
        return false;
    }
    return isChildTree(father->left_,child->left_)//L
    &&isChildTree(father->right_,child->right_);//R
   }
   Node *getLCA(Node *node,int val1,int val2) 
   {//从根节点往下走，找一个节点的值，这个值处于val1和val2之间
    if(node==nullptr)
    {
        return nullptr;
    }
    if((comp_(node->data_,val1))&&comp_(node->data_,val2))
    {
        return getLCA(node->right_,val1,val2);
    }
    else if((comp_(val1,node->data_))&&comp_(val2,node->data_))
    {
        return getLCA(node->left_,val1,val2);
    }
    else
    {
        return node;
    }
   }
   void mirror01(Node *node)
    {
        if(node==nullptr)
            return ;

            //前序遍历
        Node *tmp=node->left_;
        node->left_=node->right_;
        node->right_=tmp;

        mirror01(node->left_);
        mirror01(node->right_);
    }
   bool mirror02(Node *node1,Node *node2)
   {
    if(node1==nullptr&&node2==nullptr)
    {
        return true;
    }
    if(node1==nullptr||node2==nullptr)//任意一个子树为空但另一个不为空，都不对称
    {
        return false;
    }
    if(node1->data_!=node2->data_)
    {
        return false;
    }
    return mirror02(node1->left_,node2->right_)
    &&mirror02(node1->right_,node2->left_);//与起来

   }
   Node *_rebuild(int pre[],int i,int j,int in[],int m,int n)//重建二叉树递归实现
   {//中序从m开始从n结束，前序从i到j结束
    if(i>j||m>n)
    {
        return nullptr;
    }
    //创建当前子树的根节点
    Node *node=new Node(pre[i]);//拿前序的第一个数字创建子树根节点

    for(int k=m;k<=n;k++)
    {
        if(pre[i]==in[k])//k是传进来的根节点在中序的位置，求出k;即在中序遍历中找子树的根节点k
        {   //下面代码在写的时候，先写m和n，然后写i+1，然后写i+(k-m)+1。m-n等于j-i，可以利用这个办法求右子树的根位置i
            node->left_=_rebuild(pre,i+1,i+(k-m),in,m,k-1);//i+1是左子树的根节点位置
            node->right_=_rebuild(pre,i+(k-m)+1,j,in,k+1,n);//i+（k-m）+1是右子树的根节点位置
            return node;
        }
    }
    return node;//把当前节点返回回去
   }
   /* bool isBalance(Node *node)
   {
    if(node==nullptr)
    {
        return true;
    }
    if(!isBalance(node->left_))//L//效率很低
        return false;
    if(!isBalance(node->right_))//r
        return false;
    int left=high(node->left_);
    int right=high(node->right_);
    return abs(left-right)<=1;//V
    // if(abs(left-right)<=1)
    // {
    //     return true;
    // }
    // else
    // {
    //     return flase;
    // }
    } */
   int isBalance02(Node *node,int l,bool &flag)//在递归过程中，记录了节点的高度值，返回节点高度值
   {
        if(node==nullptr)
        {
            return 0;//这里改了一下，0代表空树的高度为0，然后我们让叶子的高度为1
        }
        int left=isBalance02(node->left_,l+1,flag);//L
        if(!flag)
            return left;
        int right=isBalance02(node->right_,l+1,flag);//R
        if(!flag)
            return right;
        if((abs(left-right))>1)//V采用后序遍历，先进左子树再进右子树，只有拿到左右子树的高度才能对当前节点的左右子树进行高度判断
        {
            flag= false;
        }
        return max(left,right)+1;//当前根的高度是左右两个子树中最大的一个加上自己的高度
   }
   
   Node *root_;
    Comp comp_;

};

void test01()//判断树，要先把private改为public才能用这个函数判断
{
    using Node=BSTree<int>::Node;
    BSTree<int>bst;
    bst.root_=new Node(40);
    Node *node1=new Node(20);
    Node *node2=new Node(60);
    Node *node3=new Node(50);
    Node *node4=new Node(80);
    bst.root_->left_=node1;
    bst.root_->right_=node2;
    node2->left_=node3;
    node2->right_=node4;
    cout<<bst.isBSTree()<<endl;
}
void test02()//判断子树
{
    int ar[]={58,67,24,0,34,62,69,5,41,64,78};
    BSTree<int>bst;
    for(int v:ar)
    {
        bst.insert(v);
    }
    using Node=BSTree<int>::Node;
    BSTree<int>bst1;
    bst1.root_=new Node(40);
    Node *node1=new Node(20);
    Node *node2=new Node(60);
    Node *node3=new Node(50);
    Node *node4=new Node(80);
    bst1.root_->left_=node1;
    bst1.root_->right_=node2;
    cout<<bst.isChildTree(bst1)<<endl;
}
void test03()//测试LCA问题
{
    int arr[]={58,67,24,0,34,62,69,5,41,64,78};
    BSTree<int>bst;
    for(int v:arr)
    {
        bst.n_insert(v);
    }
    cout<<bst.getLCA(64,41);
}
void test04()//测试镜像对称
{
    using Node=BSTree<int>::Node;
    BSTree<int>bst;
    bst.root_=new Node(40);
    Node *node1=new Node(20);
    Node *node2=new Node(20);
    Node *node3=new Node(10);
    Node *node4=new Node(15);
    Node *node5=new Node(15);
    Node *node6=new Node(10);
    bst.root_->left_=node1;
    bst.root_->right_=node2;
    node1->left_=node3;
    node1->right_=node4;
    node2->left_=node5;
   // node2->right_=node6;
    cout<<bst.mirror02()<<endl;
}
void test05()//测试重建二叉树
{
    BSTree<int>bst;
    int pre[]={58,24,0,5,34,41,67,62,64,69,78};
    int in[]={0,5,24,34,41,58,62,64,67,69,78};
    bst.rebuild(pre,0,10,in,0,10);
    bst.preOrder();
    bst.inOrder();
}
int main()
 {  
    using Elm=pair<int,string>;
    using Functor=function<bool(pair<int,string>,pair<int,string>)>;
    BSTree<Elm,Functor>bst([](Elm p1,Elm p2)->bool{
        return p1.first>p2.first;
    });
    
    //test05(); 
    //test03();
    //test01();
    // int arr[]={58,67,24,0,34,62,69,5,41,64,78};
    // BSTree<int>bst;
    // for(int v:arr)
    // {
    //     bst.n_insert(v);
    // }
    // cout<<bst.isBalance()<<endl;
    // bst.inOrder();
    // bst.mirror01();
    // bst.inOrder();

    // bst.n_insert(12);
    // //cout<<bst.n_query(12)<<endl;
    // //bst.n_remove(12);
    // //bst.n_remove(34);
    // //bst.n_remove(58);
    // bst.preOrder();
    // bst.inOrder();
    // bst.postOrder();
    // cout<<bst.high()<<" "<<bst.number()<<endl;
    // bst.levelOrder();
    // bst.n_preOrder();
    // bst.n_inOrder();
    // bst.n_postOrder();
    // bst.n_levelOrder();

    // vector<int>vec;
    // bst.findValues(vec,10,60);
    // for(int v:vec)
    // {
    //     cout<<v<<" ";
    // }
    // cout<<endl;
    // cout<<bst.isBSTree();
}