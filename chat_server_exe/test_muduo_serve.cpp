#include <iostream>
#include <muduo/net/TcpServer.h>//专门用于编写服务器的类，封装了很多细节，使用起来非常方便,封装了epoll加线程池等功能
#include <muduo/net/EventLoop.h>//事件循环对象，负责监听和分发事件
#include <muduo/net/InetAddress.h>//封装了IP地址和端口号的类，提供了很多实用的函数来处理网络地址
#include<functional>//palceholders占位符，std::bind函数需要用到这个头文件

//基于muduo库开发的聊天服务器框架
//这个框架的核心组件包括：
//1.组合TcpServer对象
//2.创建EventLoop事件循环对象的指针
//3.明确TcpServer构造函数需要什么参数,输出ChatServer构造函数
//4.在当前服务器类的构造函数当中,注册处理连接的回调函数和处理读写事件的回调函数
//5.设置合适的服务端的线程数量,muduo库会自己分配I/O线程和工作线程


class ChatServer
{
public:
    ChatServer(muduo::net::EventLoop*loop,//事件循环对象的指针
                const muduo::net::InetAddress& listenAddr,//服务器监听的地址和端口号
                const std::string& nameArg)//服务器的名字
                :_server(loop, listenAddr, nameArg),
                _loop(loop)
    {
        //给服务器注册用户连接的创建和断开回调函数
         _server.setConnectionCallback(std::bind(&ChatServer::onConnection, this, std::placeholders::_1));//placeholders占位符，std::bind函数需要用到这个头文件
        
         //给服务器注册用户读写事件的回调函数
       _server.setMessageCallback(std::bind(&ChatServer::onMessage,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));
       
       //设置服务器端的线程数量 一个I/O线程 3个工作线程
       _server.setThreadNum(4);//如果是2自动一个线程搞定连接，另一个线程处理读写事件，如果是3就是一个线程搞定连接，两个线程处理读写事件，以此类推

    }


    //开启事件循环
    void start()
    {
        //channel->setEdgeTrigger(); // 开启 ET 模式
        _server.start();//开启服务器的监听
    }




private:
    //专门处理用户的连接创建和断开 epoll listenfd accept
    void onConnection(const muduo::net::TcpConnectionPtr& conn)//隐藏了第一个参数ChatServer* this指针，所以只需要一个参数TcpConnectionPtr了
    {
        if(conn->connected())//如果是连接成功了
        {   //localAddress()获取服务器的地址和端口号，peerAddress()获取客户端的地址和端口号，toIpPort()将地址和端口号转换成字符串格式输出
            std::cout<<"新连接:"<<conn->peerAddress().toIpPort()<<" -> "<<conn->localAddress().toIpPort()<<"state:online"<<std::endl;//输出连接的客户端地址和服务器地址
        }
        else//如果是断开了
        {
           std::cout<<"连接断开:"<<conn->peerAddress().toIpPort()<<" -> "<<conn->localAddress().toIpPort()<<"state:offline"<<std::endl;//输出连接的客户端地址和服务器地址
            conn->shutdown();//关闭连接，触发服务器的断开回调函数，服务器会自动从连接列表中删除这个连接对象，释放资源
        }
      
    }

    //专门处理用户的读写事件
    void onMessage(const muduo::net::TcpConnectionPtr&conn,//表示连接
                    muduo::net::Buffer*buf,//缓冲区Buffer类封装了一个可读写的内存块，提供了很多实用的函数来处理数据的读写
                    muduo::Timestamp receiveTime)//接受收到数据的事件信息
    {
        //retrieveAllAsString()从缓冲区中读取所有数据并转换成字符串格式输出
        std::string msg=buf->retrieveAllAsString();//从缓冲区中读取所有数据并转换成字符串格式输出
        
        //toString()将时间戳转换成字符串格式输出
        std::cout<<"recv data:"<<msg<<"time"<<receiveTime.toString()<<std::endl;
    }


    //没有默认构造函数了，因为TcpServer没有默认构造函数了
    muduo::net::TcpServer _server;//muduo库中专门用于编写服务器的类，封装了很多细节，使用起来非常方便,封装了epoll加线程池等功能
    muduo::net::EventLoop *_loop;//事件循环对象，负责监听和分发事件

};

int main() {
   
    //创建事件循环对象
    muduo::net::EventLoop loop;

    //创建服务器对象，指定服务器监听的地址和端口号，以及服务器的名字
    muduo::net::InetAddress addr("0.0.0.0",6000);//服务器监听的地址和端口号,0.0.0.0表示监听所有网卡的IP地址，6000是端口号
    ChatServer server(&loop,addr,"ChatServer");//服务器的名字

    server.start();//开启服务器的监听

    loop.loop();//开启事件循环,阻塞事件等待,但所有IO操作都是非阻塞的

    return 0;
}


//make -j4 = 多线程加速编译，不加会慢死！


// 【第一步】进入 muduo 目录
// bash
// 运行
// cd ~/code/projects/chat_server_exe/muduo
// 【第二步】创建并进入 build
// bash
// 运行
// mkdir build
// cd build
// 【第三步】配置安装路径（你已经做过）
// bash
// 运行
// cmake .. -DCMAKE_INSTALL_PREFIX=../muduo_install 前面那个是安装路径变量，后面那个是安装路径，注意路径要正确
// 【第四步】加速编译 muduo（重点）
// bash
// 运行
// make -j4 
// 【第五步】安装生成 muduo_install（重点）
// bash
// 运行
// make install
// 六、最终结果（你现在已经完成）
// plaintext
// muduo/
// └── muduo_install/
//      ├── include/   ← muduo头文件
//      └── lib/       ← muduo库文件

//然后在自己项目的根目录中创建一个 CMakeLists.txt 文件，并且创建build文件夹在里面cmake ..
//然后用make -j4编译，最后就可以在build文件夹中看到生成的可执行文件了！