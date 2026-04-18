#include <nlohmann/json.hpp>
using json = nlohmann::json;
using namespace std;
#include <iostream>
#include <thread>
#include <string>
#include <vector>
#include <chrono>
#include <functional>
#include <unordered_map>
#include <ctime>

#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "group.hpp"
#include "user.hpp"
#include "public.hpp"

// 记录当前系统登录的用户信息
User g_currentUser;

// 记录当前登录用户的好友列表
std::vector<User> g_currentUserFriendList;

// 记录当前用户的群组列表信息
std::vector<Group> g_currentUserGroupList;

// 显示当前登录成功用户的基本信息
void showCurrentUserData();

// 接受线程
void readTaskHandler(int clientfd);
// 获取系统时间(聊天信息需要添加的时间信息)
// std::string getCurrentTime();
// 主聊天页面系统
void mainMenu(int clientfd);

// bool控制主菜单页面程序
bool isMainMenuRuning = false;

// 聊天客户端程序实现,main线程用作发线程,子线程用作接受线程
int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        cerr << "command invalid! example: ./ChatClient 127.0.0.1 8000" << endl;
        exit(-1);
    }

    // 通过解析命令参数传递的ip和port
    char *ip = argv[1];
    uint16_t port = atoi(argv[2]);

    // 创建client端的socket
    int clientfd = socket(AF_INET, SOCK_STREAM, 0);
    if (-1 == clientfd)
    {
        cerr << "socket create error" << endl;
        exit(-1);
    }

    // 填写client需要连接的server信息ip和port
    sockaddr_in server;
    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr(ip); // 将点分十进制给转化为网络的二进制
    server.sin_port = htons(port);

    // client和server进行连接
    if (-1 == connect(clientfd, (sockaddr *)&server, sizeof(sockaddr_in)))
    {
        cerr << "connect server error" << endl;
        close(clientfd);
        exit(-1);
    }

    // main线程用于接受用户的输入,负责发送数据
    while (1)
    {
        // 显示首页界面 登录 注册 退出
        cout << "===================" << endl;
        cout << "1.login" << endl;
        cout << "2.register" << endl;
        cout << "3.quit" << endl;
        cout << "===================" << endl;
        cout << "choice" << endl;
        int choice = 0;
        cin >> choice;
        cin.get(); // 读掉缓冲区残留的回车

        switch (choice)
        {
        case 1: // login业务
        {
            int id = 0;
            char pwd[50] = {0};
            cout << "userid:";
            cin >> id;
            cin.get(); // 读掉缓冲区残留的回车
            cout << "userpassword:";
            cin.getline(pwd, 50);

            json js;
            js["msgid"] = LOGIN_MSG;
            js["id"] = id;
            js["password"] = pwd;
            string request = js.dump();

            int len = send(clientfd, request.c_str(), strlen(request.c_str()) + 1, 0);
            if (len == -1)
                cerr << "send login msg error:" << endl;
            else
            {
                char buffer[1024] = {0};
                len = recv(clientfd, buffer, 1024, 0);
                if (-1 == len)
                {
                    cerr << "recv login response error" << endl;
                }
                else
                {
                    json responsejs = json::parse(buffer);
                    if (0 != responsejs["errno"].get<int>()) // 登录失败
                    {
                        cerr << responsejs["errmsg"] << endl;
                    }
                    else // 登录成功
                    {
                        // 记录当前用户的id和name
                        g_currentUser.setId(responsejs["id"].get<int>());
                        g_currentUser.setName(responsejs["name"]);

                        // 记录当前用户的好友列表信息
                        if (responsejs.contains("friends")) // contains判断有没有这个键
                        {
                            // 初始化
                            g_currentUserFriendList.clear();

                            vector<string> vec = responsejs["friends"];
                            for (string &str : vec)
                            {
                                json js = json::parse(str);
                                User user;
                                user.setId(js["id"].get<int>());
                                user.setName(js["name"]);
                                user.setState(js["state"]);
                                g_currentUserFriendList.push_back(user);
                            }
                        }

                        // 记录当前用户的群组列表信息
                        if (responsejs.contains("groups"))
                        {
                            // 初始化
                            g_currentUserGroupList.clear();

                            vector<string> vec1 = responsejs["groups"];
                            for (string &groupstr : vec1)
                            {

                                json grpjs = json::parse(groupstr);
                                Group group;
                                group.setId(grpjs["id"].get<int>());
                                group.setName(grpjs["groupname"]);
                                group.setDesc(grpjs["groupdesc"]);

                                vector<string> vec2 = grpjs["users"];
                                for (string &userstr : vec2)
                                {
                                    GroupUser user;
                                    json js = json::parse(userstr);
                                    user.setId(js["id"].get<int>());
                                    user.setName(js["name"]);
                                    user.setState(js["state"]);
                                    user.setRole(js["role"]);
                                    group.getUsers().push_back(user);
                                }

                                g_currentUserGroupList.push_back(group);
                            }
                        }
                        // 显示登录用户的基本信息
                        showCurrentUserData();

                        // 显示当前用户的离线消息,个人聊天信息或者群组消息
                        if (responsejs.contains("offlinemsg"))
                        {
                            vector<string> vec = responsejs["offlinemsg"];
                            for (string &str : vec)
                            {
                                json js = json::parse(str);

                                cout << "[" << js["id"] << "]" << js.value("name", string("")) << "said:" << js.value("msg", string("")) << endl;

                                // cout << "群消息[" << js["groupid"] << "]" << "[" << js["id"] << "]" << js["name"].get<string>() << "said:" << js["msg"].get<string>() << endl;

                                // time+[id]+name+"said:"+xxx    time字段不知道在那后后面再加吧
                                // cout<<"["<<js["id"]<<"]"<<js["name"]<<"said:"<<js["msg"]<<endl;
                            }
                        }

                        static int threadnumber = 0;
                        if (threadnumber == 0)
                        {
                            // 登录成功,启动接受线程负责接受数据:该线程只启动一次,因为无论是那个用户连接使用的clientfd一直是同一个
                            std::thread readTask(readTaskHandler, clientfd);
                            readTask.detach();
                            threadnumber++;
                        }

                        isMainMenuRuning = true;
                        // 进入聊天主菜单页面
                        mainMenu(clientfd);
                    }
                }
            }
        }

        break;
        case 2: // register业务
        {
            char name[50] = {0};
            char pwd[50] = {0};
            cout << "username" << endl;
            cin.getline(name, 50);
            cout << "userpassword:";
            cin.getline(pwd, 50);

            json js;
            js["msgid"] = REG_MSG;
            js["name"] = name;
            js["password"] = pwd;
            string request = js.dump();

            int len = send(clientfd, request.c_str(), strlen(request.c_str()) + 1, 0);
            if (len == -1)
            {
                cerr << "send reg msg error:" << request << endl;
            }
            else
            {
                char buffer[1024] = {0};
                len = recv(clientfd, buffer, 1024, 0); // 可能因为网络问题没发完导致json格式解析失败所以要确保已经完全发完了，但是现在是在自己的电脑上写就不搞这事了
                if (len == -1)
                {
                    cerr << "recv ref reponse error" << endl;
                }
                else
                {
                    json responsejs = json::parse(buffer);
                    if (0 != responsejs["errno"].get<int>()) // 注册失败
                    {
                        cerr << name << "is already exist,register error!" << endl;
                    }
                    else // 注册成功
                    {
                        cout << name << "register success,userid is" << responsejs["id"] << ",do not forget it!" << endl;
                    }
                }
            }
        }

        break;

        case 3: // quit业务
            close(clientfd);
            exit(0);
        default:
            cerr << "invaild input" << endl;
            break;
        }
        // return 0;就是这句导致客户端直接退出
    }

    return 0;
}

// 显示当前登录成功用户的基本信息
void showCurrentUserData()
{
    cout << "==================login user==================" << endl;
    cout << "current login user => id:" << g_currentUser.getId() << " name:" << g_currentUser.getName() << endl;
    cout << "------------------friend list------------------" << endl;

    if (!g_currentUserFriendList.empty())
    {
        for (User &user : g_currentUserFriendList)
        {
            cout << user.getId() << " " << user.getName() << " " << user.getState() << endl;
        }
    }

    cout << "------------------group list------------------" << endl;

    if (!g_currentUserGroupList.empty())
    {
        for (Group &group : g_currentUserGroupList)
        {
            cout << group.getId() << " " << group.getName() << " " << group.getDesc() << endl;

            // 遍历群成员
            for (GroupUser &user : group.getUsers())
            {
                cout << user.getId() << " " << user.getName() << " " << user.getState()
                     << " " << user.getRole() << endl;
            }
        }
    }

    cout << "=============================================" << endl;
}

// 接收线程
void readTaskHandler(int clientfd)
{
    while (1)
    {
        char buffer[1024] = {0};
        int len = recv(clientfd, buffer, 1024, 0);
        if (-1 == len || 0 == len)
        {
            close(clientfd);
            exit(-1);
        }

        // 接收ChatServer转发的数据,反序列化
        json js = json::parse(buffer);
        int msgtype = js["msgid"].get<int>();
        if (ONE_CHAT_MSG == msgtype)
        { // 一对一聊天消息
            cout << "[" << js["id"] << "]" << js.value("name", string("")) << " said: " << js.value("msg", string("")) << endl;
            continue;
        }
        else if (CREATE_GROUP_MSG_ACK == msgtype)
        {
            int err = js["errno"].get<int>();
            if (err == 0)
            {
                // 把新群加入本地群列表
                Group g;
                g.setId(js["groupid"].get<int>());
                g.setName(js["groupname"].get<string>());
                g.setDesc(js["groupdesc"].get<string>());
                g_currentUserGroupList.push_back(g);
                cout << "创建群成功，群ID=" << g.getId() << " 名称=" << g.getName() << endl;
            }
            else
            {
                if (js.contains("errmsg"))
                    cout << "创建群失败: " << js["errmsg"].get<string>() << endl;
                else
                    cout << "创建群失败" << endl;
            }
            continue;
        }
        else if (ADD_GROUP_MSG_ACK == msgtype)
        {
            int err = js["errno"].get<int>();
            if (err == 0)
            {
                cout << "加入群组成功" << endl;
            }
            else
            {
                if (js.contains("errmsg"))
                    cout << "加入群组失败: " << js["errmsg"].get<string>() << endl;
                else
                    cout << "加入群组失败" << endl;
            }
            continue;
        }
        else if (GROUP_CHAT_MSG == msgtype)
        {
            cout << "群消息[" << js["groupid"] << "]" << "[" << js["id"] << "]" << js.value("name", string("")) << " said:" << js.value("msg", string("")) << endl;
            continue;
        }
    }
}

// "help" command handler
void help(int fd = 0, string str = "");
// "chat" command handler
void chat(int, string);
// "addfriend" command handler
void addfriend(int, string);
// "creategroup" command handler
void creategroup(int, string);
// "addgroup" command handler
void addgroup(int, string);
// "groupchat" command handler
void groupchat(int, string);
// "loginout" command handler
void loginout(int, string);

// 系统支持的客户端命令列表
unordered_map<string, string> commandMap = {
    {"help", "显示所有支持的命令，格式help"},
    {"chat", "一对一聊天，格式chat:friendid:message"},
    {"addfriend", "添加好友，格式addfriend:friendid"},
    {"creategroup", "创建群组，格式creategroup:groupname:groupdesc"},
    {"addgroup", "加入群组，格式addgroup:groupid"},
    {"groupchat", "群聊，格式groupchat:groupid:message"},
    {"loginout", "注销，格式loginout"}};

// 注册系统支持的客户端命令处理
std::unordered_map<string, function<void(int, string)>> commandHandlerMap = {
    {"help", help},
    {"chat", chat},
    {"addfriend", addfriend},
    {"creategroup", creategroup},
    {"addgroup", addgroup},
    {"groupchat", groupchat},
    {"loginout", loginout}

};

// 主聊天页面程序
void mainMenu(int clientfd)
{
    help();

    char buffer[1024] = {0};
    while (isMainMenuRuning)
    {
        cin.getline(buffer, 1024);
        string commandbuf(buffer);
        string command; // 存储命令
        int idx = commandbuf.find(":");
        if (-1 == idx)
        {
            command = commandbuf;
        }
        else
        {
            command = commandbuf.substr(0, idx);
        }
        auto it = commandHandlerMap.find(command);
        if (it == commandHandlerMap.end())
        {
            cerr << "invalid input command!" << endl;
            continue;
        }

        // 调用相应命令的事件处理回调，mainMenu对修改封闭，添加新功能不需要修改该函数
        it->second(clientfd, commandbuf.substr(idx + 1, commandbuf.size() - idx)); // 调用命令处理方法
    }
}

//"help" command handler
void help(int, string)
{
    cout << "show command list" << endl;
    for (auto &p : commandMap)
    {
        cout << p.first << ":" << p.second << endl;
    }
    cout << endl;
}

// addfriend command handler
void addfriend(int clientfd, string str)
{
    int friendid = atoi(str.c_str());
    json js;
    js["msgid"] = ADD_FRIEND_MSG;
    js["id"] = g_currentUser.getId();
    js["friendid"] = friendid;
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
    if (len == -1)
    {
        cerr << "send addfriend msg error" << buffer << endl;
    }
}

// chat command handler
void chat(int clientfd, string str)
{
    int idx = str.find(":"); // friend:message
    if (-1 == idx)
    {
        cerr << "chat command invaild" << endl;
        return;
    }

    int friendid = atoi(str.substr(0, idx).c_str());
    string message = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = ONE_CHAT_MSG;
    js["id"] = g_currentUser.getId();
    js["name"] = g_currentUser.getName();
    js["toid"] = friendid;
    js["msg"] = message;
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
    if (len == -1)
        cerr << "send chat msg error->" << buffer << endl;
}

// creategroup command handler groupname::groupdesc
void creategroup(int clientfd, string str)
{
    int idx = str.find(":");
    if (idx == -1)
    {
        cerr << "creategroup command invalid!" << endl;
        return;
    }

    string groupname = str.substr(0, idx);
    string groupdesc = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = CREATE_GROUP_MSG;
    js["id"] = g_currentUser.getId();
    js["groupname"] = groupname;
    js["groupdesc"] = groupdesc;
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
    if (len == -1)
        cerr << "send creategroup msg error" << buffer << endl;
}

// addgroup command handler
void addgroup(int clientfd, string str)
{
    int groupid = atoi(str.c_str());
    json js;
    js["msgid"] = ADD_GROUP_MSG;
    js["id"] = g_currentUser.getId();
    js["groupid"] = groupid;
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
    if (len == -1)
        cerr << "send addgroup msg error->" << buffer << endl;
}

// groupchat command handler
void groupchat(int clientfd, string str)
{
    int idx = str.find(":");
    if (idx == -1)
    {
        cerr << "groupchat command invalid" << endl;
        return;
    }

    int groupid = atoi(str.substr(0, idx).c_str());
    string message = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = GROUP_CHAT_MSG;
    js["id"] = g_currentUser.getId();
    js["groupid"] = groupid;
    js["msg"] = message;
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
    if (len == -1)
        cerr << "send groupchat msg error->" << buffer << endl;
}

// loginout command handler  groupid message
void loginout(int clientfd, string str)
{
    json js;
    js["msgid"] = LOGINOUT_MSG;
    js["id"] = g_currentUser.getId();

    string buffer = js.dump();
    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);
    if (len == -1)
        cerr << "send addfriend msg error" << buffer << endl;
    else
    {
        isMainMenuRuning = false;
    }
}

// 获取系统时间(聊天信息需要添加时间信息)
// string getCurrentTime()
// {
// }