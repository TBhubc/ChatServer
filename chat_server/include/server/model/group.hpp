#ifndef GROUP_H
#define GROUP_H

#include<string>
#include<vector>
#include"groupuser.hpp"

// User表的ORM类（这里实际是 Group 表的ORM类）
class Group
{
public:
    // 带默认参数的构造函数
    Group(int id = -1, std::string name = "", std::string desc = "")
    {
        this->id = id;
        this->name = name;
        this->desc = desc;
    }

    // 设置成员变量
    void setId(int id) { this->id = id; }
    void setName(std::string name) { this->name = name; }
    void setDesc(std::string desc) { this->desc = desc; }

    // 获取成员变量
    int getId() { return this->id; }
    std::string getName() { return this->name; }
    std::string getDesc() { return this->desc; }

    // 获取群成员列表（引用返回，方便外部直接修改）
    std::vector<GroupUser>& getUsers() { return this->users; }

private:
    int id;                  // 群组ID
    std::string name;         // 群组名称
    std::string desc;         // 群组描述
    std::vector<GroupUser> users; // 群内成员列表
};


#endif