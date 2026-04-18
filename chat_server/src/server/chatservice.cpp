#include "chatservice.hpp"
#include "public.hpp"
#include <muduo/base/Logging.h> //日志库 muduo 的日志分了多个级别，从低到高：LOG_DEBUG（调试信息）→ LOG_INFO（普通运行信息）→ LOG_WARN（警告）→ LOG_ERROR（错误）→ LOG_FATAL（致命错误）
#include <string>
#include <vector>
#include "friendModel.hpp"
#include <map>
ChatService *ChatService::instance()
{
    static ChatService service;
    return &service;
}

// 注册消息及对应的Handler回调函数
ChatService::ChatService()
{
    _msgHandlerMap.insert({LOGIN_MSG, std::bind(&ChatService::login, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)});
    _msgHandlerMap.insert({REG_MSG, std::bind(&ChatService::reg, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)});
    _msgHandlerMap.insert({ONE_CHAT_MSG, std::bind(&ChatService::oneChat, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)});
    _msgHandlerMap.insert({ADD_FRIEND_MSG, std::bind(&ChatService::addFriend, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)});
    _msgHandlerMap.insert({CREATE_GROUP_MSG, std::bind(&ChatService::createGroup, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)});
    _msgHandlerMap.insert({ADD_GROUP_MSG, std::bind(&ChatService::addGroup, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)});
    _msgHandlerMap.insert({GROUP_CHAT_MSG, std::bind(&ChatService::groupChat, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)});
    _msgHandlerMap.insert({LOGINOUT_MSG, std::bind(&ChatService::loginout, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)});

    // 连接redis服务器
    if (_redis.connect())
    {
        // 设置上报消息的回调函数
        _redis.init_notify_handler(std::bind(&ChatService::handleRedisSubscribeMessage, this, std::placeholders::_1, std::placeholders::_2));
    }
}

// 服务器异常,业务重置方法
void ChatService::reset()
{
    // 把online状态的用户,设置成offline
    _userModel.resetState();
}

// 获取消息对应的处理器
MsgHandler ChatService::getHandler(int msgid)
{
    auto it = _msgHandlerMap.find(msgid);
    // 记录错误日志，msgid没有对应的Handler处理函数
    if (it == _msgHandlerMap.end())
    {
        // 记录错误日志
        // LOG_ERROR<<"msgid:"<<msgid<<" can not find handler!";
        // std::string errstr="msgid:"+std::to_string(msgid)+" can not find handler!";
        // 返回一个默认的Handler，空操作
        return [=](const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp receiveTime)
        {
            LOG_ERROR << "msgid:" << msgid << " can not find handler!"; // 自动换行
        };
    }
    else
    {
        return it->second;
    }
}
// 处理登录业务  id pwd
void ChatService::login(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp receiveTime)
{
    int id = js["id"].get<int>();
    std::string pwd = js["password"];

    User user = _userModel.query(id);

    if (user.getId() == id && user.getPassword() == pwd)
    {
        if (user.getState() == "online")
        {
            // 该用户已经登录,不允许重复登录
            json response;
            response["msgid"] = LOGIN_MSG_ACK;
            response["errno"] = 2;
            response["errmsg"] = "该账号已经登录,请重新输入新账号";
            conn->send(response.dump());
        }

        // 登录成功,记录用户连接信息
        {
            std::lock_guard<std::mutex> lock(_connMutex);
            _userConnMap.insert({id, conn});
        }

        // id用户成功后,向redis订阅channel(id)
        _redis.subsrcibe(id);

        // 登录成功,更新用户状态信息 state offline->online
        user.setState("online");
        _userModel.updateState(user);
        json response;
        response["msgid"] = LOGIN_MSG_ACK;
        response["errno"] = 0;
        response["id"] = user.getId();
        response["name"] = user.getName();

        // 查询该用户是否有离线信息
        std::vector<std::string> vec = _offlineMsgModel.query(id);
        if (!vec.empty())
        {
            response["offlinemsg"] = vec;
            // 读取该用户的离线消息后,把该用户的所有离线消息删除掉
            _offlineMsgModel.remove(id);
        }

        // 查询该用户的好友信息并返回
        std::vector<User> userVec = _friendModel.query(id);
        if (!userVec.empty())
        {
            std::vector<std::string> vec2;
            for (User &user : userVec)
            {
                json js;
                js["id"] = user.getId();
                js["name"] = user.getName();
                js["state"] = user.getState();
                vec2.push_back(js.dump());
            }
            response["friends"] = vec2;
        }

        // 查询用户的群组信息
        vector<Group> groupserVec = _groupModel.queryGroups(id);
        if (!groupserVec.empty())
        {
            // group:[{group:[xxx,xxx,xxx,xxx]}]
            vector<string> groupV;
            for (Group &group : groupserVec)
            {
                json grpjson;
                grpjson["id"] = group.getId();
                grpjson["groupname"] = group.getName();
                grpjson["groupdesc"] = group.getDesc();
                vector<string> userV;
                for (GroupUser &user : group.getUsers())
                {
                    json js;
                    js["id"] = user.getId();
                    js["name"] = user.getName();
                    js["state"] = user.getState();
                    js["role"] = user.getRole();
                    userV.push_back(js.dump());
                }
                grpjson["users"] = userV;
                groupV.push_back(grpjson.dump());
            }
            response["groups"] = groupV;
        }

        conn->send(response.dump());
    }
    else
    {
        // 该用户不存在登录失败
        json response;
        response["msgid"] = LOGIN_MSG_ACK;
        response["errno"] = 1;
        response["errmsg"] = "用户名或是密码错误";
        conn->send(response.dump());
    }
}

// 处理注册业务 name password
void ChatService::reg(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp receiveTime)
{ // LOG_INFO表示记录普通运行信息，LOG_ERROR表示记录错误信息，LOG_WARN表示记录警告信息，LOG_DEBUG表示记录调试信息，LOG_FATAL表示记录致命错误信息
    // LOG_INFO<<"do reg service!!!";

    std::string name = js["name"];
    std::string password = js["password"];

    User user;
    user.setName(name);
    user.setPassword(password);
    bool state = _userModel.insert(user);
    if (state)
    { // 注册成功
        json response;
        response["msgid"] = REG_MSG_ACK;
        response["errno"] = 0;
        response["id"] = user.getId();
        conn->send(response.dump()); // dump()函数用于将JSON对象转换为字符串格式，返回一个std::string类型的结果，参数是一个JSON对象，通常在需要将JSON数据发送到网络或者保存到文件等场景中，需要将JSON对象转换为字符串格式，以便进行传输和存储，例如可以通过json js; js["name"] = "Alice"; std::string str = js.dump();来将一个JSON对象转换为字符串格式，以便后续的使用和处理。
    }
    else
    {
        // 注册失败
        json response;
        response["msgid"] = REG_MSG_ACK;
        response["errno"] = 1;
        conn->send(response.dump());
    }
}

// 处理客户端异常退出
void ChatService::clientCloseException(const muduo::net::TcpConnectionPtr &conn)
{
    User user;
    {
        std::lock_guard<std::mutex> lock(_connMutex);

        for (auto it = _userConnMap.begin(); it != _userConnMap.end(); ++it)
        {
            if (it->second == conn)
            {
                // 从map表中删除用户的链接信息
                user.setId(it->first);
                _userConnMap.erase(it);
                break;
            }
        }
    }

    // 用户注销,相当于就是下线,在redis中取消订阅通道
    _redis.unsubsrcibe(user.getId());

    // 更新用户的状态信息 确实有这个用户
    if (user.getId() != -1)
    {
        user.setState("offline");
        _userModel.updateState(user);
    }
}

// 处理注销业务
void ChatService::loginout(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp time)
{
    int userid = js["id"].get<int>();

    {
        lock_guard<std::mutex> lock(_connMutex);
        auto it = _userConnMap.find(userid);
        if (it != _userConnMap.end())
        {
            _userConnMap.erase(it);
        }
    }

    //取消订阅
    _redis.unsubsrcibe(userid);

    User user(userid, "", "", "offline");
    _userModel.updateState(user);
}

// 一对一聊天业务
void ChatService::oneChat(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp time)
{
    int toid = js["toid"].get<int>();
    {
        std::lock_guard<std::mutex> lock(this->_connMutex);
        auto it = _userConnMap.find(toid);
        if (it != _userConnMap.end())
        {
            // toid在线，转发消息    服务器主动转发消息给toid用户
            it->second->send(js.dump());
            return;
        }
    }

    // 查询toid是否在线
    User user = _userModel.query(toid);
    if (user.getState() == "online")
    {
        _redis.publish(toid, js.dump());
        return;
    }

    // toid不在线,存储消息
    _offlineMsgModel.insert(toid, js.dump());
}

// 添加好友业务 msgid id friend
void ChatService::addFriend(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp time)
{
    int userid = js["id"].get<int>();
    int friendid = js["friendid"].get<int>();

    // 存储好友信息
    _friendModel.insert(userid, friendid);
}

// 创造群组
void ChatService::createGroup(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp time)
{
    int userid = js["id"].get<int>();
    std::string name = js["groupname"];
    std::string desc = js["groupdesc"];

    // 存储创建的群组消息
    Group group(-1, name, desc);
    json response;
    response["msgid"] = CREATE_GROUP_MSG_ACK;
    if (_groupModel.createGroup(group))
    {
        // 存储群组创建人信息
        bool ok = _groupModel.addGroup(userid, group.getId(), "creator"); // 因为数据库中用户在群中的身份只能是creator和normal我以前写的create导致我改了5个小时，真是难受死我了
        if (ok)
        {
            response["errno"] = 0;
            response["groupid"] = group.getId();
            response["groupname"] = group.getName();
            response["groupdesc"] = group.getDesc();
        }
        else
        {
            response["errno"] = 1;
            response["errmsg"] = "create success but add creator failed";
        }
    }
    else
    {
        response["errno"] = 1;
        response["errmsg"] = "create group failed";
    }

    conn->send(response.dump());
}

// 加入群组业务
void ChatService::addGroup(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp time)
{
    int userid = js["id"].get<int>();
    int groupid = js["groupid"].get<int>();
    bool ok = _groupModel.addGroup(userid, groupid, "normal");
    // 向客户端发送加入群组结果
    json response;
    response["msgid"] = ADD_GROUP_MSG_ACK;
    if (ok)
    {
        response["errno"] = 0;
    }
    else
    {
        response["errno"] = 1;
        response["errmsg"] = "join group failed (group may not exist or DB error)";
    }
    conn->send(response.dump());
}

// 群组聊天业务
void ChatService::groupChat(const muduo::net::TcpConnectionPtr &conn, json &js, muduo::Timestamp time)
{
    // 1. 从请求中解析关键信息
    int userid = js["id"].get<int>();       // 发送者用户ID
    int groupid = js["groupid"].get<int>(); // 目标群组ID

    // 2. 查询群内除自己外的所有成员ID列表
    // 这里返回的是 vector<int>，只存ID，不存消息内容
    std::vector<int> useridVec = _groupModel.queryGroupUsers(userid, groupid);

    // 加锁：保证用户连接映射表的线程安全
    std::lock_guard<std::mutex> lock(_connMutex);
    // 3. 遍历群成员，处理在线/离线消息
    for (int id : useridVec)
    {

        auto it = _userConnMap.find(id);

        if (it != _userConnMap.end())
        {
            // 分支1：用户在线 → 直接转发消息
            // js.dump() 会把 JSON 对象序列化成字符串发送
            it->second->send(js.dump());
        }
        else
        {
            User user = _userModel.query(id);
            if (user.getState() == "online")
            {
                _redis.publish(id, js.dump());
            }
            else
            {
                // 存储离线消息
                _offlineMsgModel.insert(id, js.dump());
            }
        }
    }
}

// 从redis消息队列中获取订阅的消息
void ChatService::handleRedisSubscribeMessage(int userid, std::string msg)
{
    json js = json::parse(msg.c_str());

    lock_guard<std::mutex> lock(_connMutex);
    auto it = _userConnMap.find(userid);

    if (it != _userConnMap.end())
    {
        it->second->send(js.dump());
    }

    // 存储该用户的离线消息
    _offlineMsgModel.insert(userid, msg);
}