#ifndef REDIS_H
#define REDIS_H

#include<hiredis/hiredis.h>
#include<thread>
#include<functional>
#include<string>

/*
redis作为集群服务器通信的基于发布-订阅消息队列时，会遇到两个难搞的bug问题，参考我的博客详细描述：
https://blog.csdn.net/QIANGWEIYUAN/article/details/97895611
*/

class Redis
{
public:
    Redis();
    ~Redis();

    //连接redis服务器
    bool connect();

    //向redis指定的通道channel发布消息
    bool publish(int channel,std::string message);

    //向redis指定的通道subsrcibe订阅消息
    bool subsrcibe(int channel);

    //向redis指定的通道subsrcibe取消订阅消息
    bool unsubsrcibe(int channel);

    //在独立线程中接收订阅通道中的消息
    void observer_channel_message();

    //初始化业务层上报通道消息的回调对象
    void init_notify_handler(std::function<void(int,std::string)>fn);

private:
    //hiredis同步上下文对象,负责publish消息
    redisContext*_publish_context;

    //为啥搞两个因为订阅消息后会阻塞住

    //hiredis同步上下文对象,负责subsrcibe消息
    redisContext*_subscribe_context;

    //回调操作,收到订阅的消息,给service层上报
    std::function<void(int,std::string)>_notify_message_handler;

};




#endif