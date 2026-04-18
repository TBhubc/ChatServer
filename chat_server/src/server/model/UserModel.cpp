#include "UserModel.hpp"
#include "db/db.h"
#include<iostream>

//User表的增加方法
bool UserModel::insert(User& user)
{
    char sql[1024]={0};
    //sprintf函数用于将格式化的数据写入字符串中，返回写入的字符数，如果发生错误则返回一个负值，参数包括一个字符数组的指针、一个格式字符串和可选的参数列表，格式字符串中可以包含格式说明符，用于指定要写入的数据的类型和格式，例如%s表示字符串，%d表示整数等，在UserModel::insert方法中，使用sprintf函数将用户信息格式化为一条SQL插入语句，并存储在sql字符数组中，以便后续执行数据库操作。
    sprintf(sql,"insert into User(name,password,state) values('%s','%s','%s')",user.getName().c_str(),user.getPassword().c_str(),user.getState().c_str());//这个语句就是把后面的字符串放到%s里面然后把第二个参数一起加到sql里面，c_str()是把string类型转换成const char*类型，因为sprintf函数需要的是const char*类型的参数，而不是string类型，所以需要调用c_str()方法来获取string对象内部的字符数组指针，以便正确地将字符串数据传递给sprintf函数进行格式化处理。
    MySQL mysql;
    if(mysql.connect())
    {
        if(mysql.update(sql))
        {   //获取出入成功用户数据生成的主键id
            user.setId(mysql_insert_id(mysql.getConnection()));//mysql_insert_id函数用于获取最近一次插入操作生成的主键ID，返回一个无符号长整数，如果没有生成主键ID或者发生错误则返回0，参数是一个MYSQL连接对象的指针，通常在执行完INSERT语句后需要调用mysql_insert_id函数来获取新插入记录的主键ID，以便进行后续的处理和使用，例如可以将该ID设置到对应的User对象中，以便在后续的操作中使用该ID来标识和操作该用户记录。
            return true;
        }
    }
    return false;
}


User UserModel::query(int id)
{
    //1.组装sql语句
    char sql[1024]={0};
    sprintf(sql,"select * from User where id=%d",id);

    MySQL mysql;
    if(mysql.connect())
    {
        MYSQL_RES*res=mysql.query(sql);//res的内存是分配的
        if(res!=nullptr)
        {   //mysql_fetch_row是查询一行数据返回值是MYSQL_ROW   
            MYSQL_ROW row=mysql_fetch_row(res);//MYSQL_ROW是一个char**类型的字符串数组储存返回的行row[0],row[n]
            if(row!=nullptr)
            {
                User user;
                user.setId(atoi(row[0]));
                user.setName(row[1]);
                user.setPassword(row[2]);
                user.setState(row[3]);
                mysql_free_result(res);
                return user;
            }
        }

    }
    return User();

}



//更新用户的状态信息
bool UserModel::updateState(User user)
{
    //1.组装sql语句
    char sql[1024]={0};
    //sql语句中%s得加''像'%s'这样
    sprintf(sql,"update User set state ='%s' where id=%d",user.getState().c_str(),user.getId());

    MySQL mysql;
    if(mysql.connect())
    {
        if(mysql.update(sql))
        {
            return true;
        }
    }

    return false;

}

//重置用户的状态信息
void UserModel::resetState()
{
    //组装sql语句
    char sql[1024]={0};
    sprintf(sql,"update User set state ='offline' where state ='online'");

    MySQL mysql;
    if(mysql.connect())
    {
        mysql.update(sql);
    }


}