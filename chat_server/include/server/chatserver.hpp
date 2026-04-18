//头文件保护
#ifndef CHATSERVER_H
#define CHATSERVER_H

#include<muduo/net/TcpServer.h>
#include<muduo/net/EventLoop.h>
#include<string>
#include<iostream>

//聊天服务器类
class ChatServer
{
public:
    //初始化聊天服务器对象
    ChatServer(muduo::net::EventLoop* loop, const muduo::net::InetAddress& listenAddr,const std::string& nameArg);

    //启动聊天服务器
    void start();

private:
    //回调函数，连接事件的回调函数
    void onConnection(const muduo::net::TcpConnectionPtr& conn);

    //回调函数，消息事件的回调函数
    void onMessage(const muduo::net::TcpConnectionPtr& conn, muduo::net::Buffer* buffer, muduo::Timestamp receiveTime);

    muduo::net::TcpServer _server;//组合聊天服务器对象
    muduo::net::EventLoop *_loop;//事件循环
};

#endif 