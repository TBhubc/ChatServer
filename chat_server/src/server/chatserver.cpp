#include "chatserver.hpp"
#include<nlohmann/json.hpp>
#include"chatservice.hpp"
#include<muduo/base/Logging.h>
#include<exception>//异常处理头文件
using json=nlohmann::json;
ChatServer::ChatServer(muduo::net::EventLoop* loop, const muduo::net::InetAddress& listenAddr, const std::string& nameArg):
    _server(loop,listenAddr,nameArg),
    _loop(loop)
{
    //注册连接事件的回调函数
    _server.setConnectionCallback(std::bind(&ChatServer::onConnection,this,std::placeholders::_1));
    //注册消息事件的回调函数
    _server.setMessageCallback(std::bind(&ChatServer::onMessage,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));
    //设置线程数量
    _server.setThreadNum(4);

}

//启动聊天服务器
void ChatServer::start()
{    _server.start();
}

//连接事件的回调函数
void ChatServer::onConnection(const muduo::net::TcpConnectionPtr& conn)
{   
    //客户端断开连接，关闭连接 
    if(!conn->connected())
    {
        ChatService::instance()->clientCloseException(conn);
        conn->shutdown();
    }
   
}   

//消息事件的回调函数
void ChatServer::onMessage(const muduo::net::TcpConnectionPtr& conn,
                           muduo::net::Buffer* buffer,
                           muduo::Timestamp receiveTime)
{
    // 1. 先把收到的所有数据拿出来
    std::string buf = buffer->retrieveAllAsString();

    // 🔴 必加！打印原始数据，一眼就能看到客户端发了什么鬼东西
    LOG_INFO << "【收到客户端原始数据】: [" << buf << "]，长度：" << buf.size();

    // 2. 所有JSON操作全放在try里，异常全捕获，绝对不会崩服务
    try {
        // 3. 解析JSON，格式不对直接进catch
        json js = json::parse(buf);

        // 4. 强制校验：根节点必须是JSON对象（{}格式），不是直接报错返回
        if (!js.is_object()) {
            LOG_ERROR << "非法格式：收到的不是JSON对象！原始数据：" << buf;
            return;
        }

        // 5. 强制校验：必须有msgid字段，且是整数类型
        if (!js.contains("msgid")) {
            LOG_ERROR << "非法格式：缺少msgid字段！原始数据：" << buf;
            return;
        }
        if (!js["msgid"].is_number_integer()) {
            LOG_ERROR << "非法格式：msgid不是整数！原始数据：" << buf;
            return;
        }

        // 6. 安全取值：用at()比[]更安全，不存在直接抛明确异常
        int msgid = js.at("msgid").get<int>();
        LOG_INFO << "解析成功，消息ID：" << msgid;

        // 7. 正常执行业务
        auto msgHandler = ChatService::instance()->getHandler(msgid);
        msgHandler(conn, js, receiveTime);
    }
    // 捕获所有JSON相关异常
    catch (const json::exception& e) {
        LOG_ERROR << "JSON处理失败！错误信息：" << e.what() << "，原始数据：" << buf;
        return;
    }
    // 捕获所有其他未知异常，兜底防止崩溃
    catch (const std::exception& e) {
        LOG_ERROR << "未知错误！错误信息：" << e.what() << "，原始数据：" << buf;
        return;
    }
}