#include"redis.hpp"
#include<iostream>

Redis::Redis():_publish_context(nullptr),_subscribe_context(nullptr)//这里就是初始化了而已没有连接redis没有资源，连接成功后才有资源需要释放
{



}


Redis::~Redis()
{
    if(_publish_context!=nullptr)
    {
        redisFree(_publish_context);
    }

    if(_subscribe_context!=nullptr)
    {
        redisFree(_subscribe_context);
    }

}


bool Redis::connect()
{
    //负责publish发布消息的上下文连接
    _publish_context=redisConnect("127.0.0.1",6379);
    if(nullptr==_publish_context)
    {
        std::cerr<<"connect redis failed"<<std::endl;
    }
    //负责subscribe订阅消息的上下文连接
    _subscribe_context=redisConnect("127.0.0.1",6379);
    if(nullptr==_subscribe_context)
    {
        std::cerr<<"connect redis failed"<<std::endl;
    }


    //在单独的线程中监听订阅消息,监听通道上的事件有消息给业务层上报
    std::thread t([&](){
        observer_channel_message();

    });
    t.detach();

    std::cout<<"connect redis-server success"<<std::endl;

    return true;
}


//向redis指定的通道channel发布消息
bool Redis::publish(int channel,std::string message)
{
    // redisCommand：向Redis发送命令的核心API，参数为Redis连接上下文、Redis命令及占位符参数
    // 函数返回redisReply结构体指针，封装了Redis服务端的响应结果（成功/失败/数据等）,先把要调用的命令缓存到本地,第一个调用的函数是redisAppendCommand缓存到本地,在调用redisBufferWrite把这个命令发送到redisserver上在调用redisreply以阻塞的方式来等待这个指令的返回的结果
    // redisReply：hiredis库封装的Redis响应结果结构体，存储命令执行后的返回信息
    redisReply*reply=(redisReply*)redisCommand(_publish_context,"PUBLISH %d %s",channel,message.c_str());
    if(nullptr==reply)
    {
        std::cerr<<"publish command failed!"<<std::endl;
        return false;
    }
    freeReplyObject(reply);//上面那个是申请的空间释放掉
    return true;
}


//向redis指定的通道subscribe订阅消息
bool Redis::subsrcibe(int channel)
{
    // SUBSCRIBE命令本身会造成线程阻塞等待通道里面发生消息，这里只做订阅通道，不接收通道消息
    // 通道消息的接收专门在observer_channel_message函数中的独立线程中进行
    // 只负责发送命令，不阻塞接收redis server响应消息，否则和notifyMsg线程抢占响应资源
    if(REDIS_ERR==redisAppendCommand(this->_subscribe_context,"SUBSCRIBE %d",channel))
    {
        std::cerr<<"subscribe command failed"<<std::endl;
        return false;
    }

    //redisBUfferWrite可以循环发送到缓冲区,直到缓冲区发送完毕(done被设置为1)
    int done=0;
    while(!done)
    {
        if(REDIS_ERR==redisBufferWrite(this->_subscribe_context,&done))
        {
            std::cerr<<"subscribe command failed"<<std::endl;
            return false;
        }
    }
    //redisGetReply

    return true;
}

bool Redis::unsubsrcibe(int channel)
{
    
    if(REDIS_OK==redisAppendCommand(this->_subscribe_context,"UNSUBSCRIBE %d",channel))
    {
        std::cerr<<"unsubscribe command failed!"<<std::endl;
        return false;
    }

    //redisBUfferWrite可以循环发送到缓冲区,直到缓冲区数据发送完毕(done被设置为1),发生错误就返回REDIS_ERR,成功REDIS_OK
    int done=0;
    while(!done)
    {
        if(REDIS_ERR==redisBufferWrite(this->_subscribe_context,&done))
        {
            std::cerr<<"unsubscribe command failed!"<<std::endl;
            return false;
        }
    }
    return true;
}


//在独立线程中接收订阅通道中的消息
void Redis::observer_channel_message()
{
    redisReply*reply=nullptr;
    // redisGetReply：阻塞式从Redis连接上下文获取服务端的响应结果，SUBSCRIBE模式下专门用来接收频道推送消息
    // 函数参数1：_subscribe_context 订阅专用连接上下文
    // 函数参数2：&reply 输出型参数，用来接收Redis返回的响应结果结构体
    // 函数功能：阻塞等待，直到收到Redis推送的订阅消息才返回，专门用于SUBSCRIBE模式接收消息
    // 返回值：REDIS_OK表示成功获取响应，否则失败
    while(REDIS_OK==redisGetReply(this->_subscribe_context,(void**)&reply))
    {
        //订阅收到的消息是一个带三元素的数组,收到消息会有三个数据"message" channel 发送的消息分别放在element[3]这个数组中
        if(reply!=nullptr&&reply->element[2]!=nullptr&&reply->element[2]->str!=nullptr)
        {
            //给业务层上报通道上发送的消息
            _notify_message_handler(atoi(reply->element[1]->str),reply->element[2]->str);

        }

        freeReplyObject(reply);

    }
    std::cerr<<">>>>>>>>observer_channel_message quit<<<<<<"<<std::endl;

}


void Redis::init_notify_handler(std::function<void(int,std::string)>fn)
{
    this->_notify_message_handler=fn;
}