#ifndef GROUPUSER_H
#define GROUPUSER_H

#include "user.hpp"
#include <string>

// 群组用户，多了一个role角色信息，从User类直接继承，复用User的其它信息
class GroupUser : public User
{
public:
    void setRole(std::string role) { this->role = role; }
    std::string getRole() { return this->role; }

private:
    std::string role; // 角色：creator(创建者) / normal(普通成员)
};

#endif // GROUPUSER_H