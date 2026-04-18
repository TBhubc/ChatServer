#ifndef CHATSERVICE_H
#define CHATSERVICE_H

#include<unordered_map>
#include<functional>
#include<muduo/net/TcpConnection.h>
#include<muduo/net/EventLoop.h>
#include<muduo/net/InetAddress.h>
#include<nlohmann/json.hpp>
#include<memory>
#include"UserModel.hpp"
#include"offlinemessagemodel.hpp"
#include<mutex>
#include"friendModel.hpp"
#include"group.hpp"
#include"groupmodel.hpp"
#include"redis.hpp"
using json=nlohmann::json;

//表示处理消息的事件回调方法类型
using MsgHandler=std::function<void(const muduo::net::TcpConnectionPtr& conn, json& js, muduo::Timestamp receiveTime)>;

//聊天服务业务类
class ChatService
{
public:
    //获取单列对象的接口函数
    static ChatService* instance(); //单例模式
    //处理登录业务
    void login(const muduo::net::TcpConnectionPtr& conn,json&js,muduo::Timestamp receiveTime);
    //处理注册业务
    void reg(const muduo::net::TcpConnectionPtr&conn,json&js,muduo::Timestamp receiveTime);
    //获取消息对应的处理器
    MsgHandler getHandler(int msgid);
    //处理客户端异常退出
    void clientCloseException(const muduo::net::TcpConnectionPtr&conn);
    //一对一聊天业务
    void oneChat(const muduo::net::TcpConnectionPtr&conn,json&js,muduo::Timestamp time);
    //服务器异常,业务重置方法
    void reset();
    //添加好友业务
    void addFriend(const muduo::net::TcpConnectionPtr&conn,json&js,muduo::Timestamp time);
    //创建群聊业务
    void createGroup(const muduo::net::TcpConnectionPtr&conn,json&js,muduo::Timestamp time); 
    //加入群组
    void addGroup(const muduo::net::TcpConnectionPtr&conn, json &js, muduo::Timestamp time);
    //群组聊天业务
    void groupChat(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp time);
    //处理注销业务
    void loginout(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp time);
    //redis消息队列的回调函数
    void handleRedisSubscribeMessage(int userid,std::string msg);

private:
    ChatService();
    std::unordered_map<int,MsgHandler> _msgHandlerMap; //存储消息id和对应的业务处理方法

    //存储在线用户的通信连接    注意线程安全
    std::unordered_map<int,muduo::net::TcpConnectionPtr>_userConnMap;

    //定义互斥锁,保证_userConnMap的线程安全
    std::mutex _connMutex;

    //数据操作类对象
    UserModel _userModel;//操作User表的对象
    FriendModel _friendModel;//操作Friend表的对象
    GroupModel _groupModel;

    //消息类的操作对象
    OfflineMsgModel _offlineMsgModel;

    //redis操作对象 
    Redis _redis;


};




#endif