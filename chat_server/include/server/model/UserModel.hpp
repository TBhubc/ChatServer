#ifndef UserModel_H
#define UserModel_H

#include "user.hpp"

//UserModel类，操作User表的ORM类
class UserModel
{
public:

    //user表的增加方法
    bool insert(User& user);

    //根据用户号码查询用户信息
    User query(int id);

    //更新用户的状态信息
    bool updateState(User user);

    //重置用户的状态信息
    void resetState();
    
private:

};

#endif