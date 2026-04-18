#ifndef USER_H
#define USER_H

#include<string>


//匹配User表的ORM类
class User
{
public:
    User(int id=-1, std::string name="",std::string pwd="",std::string state="offline")
    {
        this->id=id;
        this->name=name;
        this->password=pwd;
        this->state=state;
    }

    void setId(int id){this->id=id;}
    int getId(){return id;}
    void setName(std::string name){this->name=name;}
    std::string getName(){return name;}
    void setPassword(std::string password){this->password=password;}
    std::string getPassword(){return password;}
    void setState(std::string state){this->state=state;}
    std::string getState(){return state;}


protected:
    int id;
    std::string name;
    std::string password;
    std::string state;//在线状态 online offline

};



#endif