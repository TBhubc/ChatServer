#include "db.h"
#include<muduo/base/Logging.h>


//配置数据库信息
static std::string server="127.0.0.1";
static std::string user="rootdg";
static std::string password="n20060916";
static std::string dbname="chat";//数据库名称

MySQL::MySQL()
{   //初始化数据库连接对象,mysql_init函数用于初始化一个MYSQL对象，返回一个指向MYSQL对象的指针，如果初始化失败则返回NULL，参数可以是一个已经分配好的MYSQL对象的指针，也可以是NULL，如果是NULL则函数会自动分配一个新的MYSQL对象，通常在使用MySQL数据库之前需要先调用mysql_init函数来初始化数据库连接对象，以便后续的连接和操作数据库。
    _conn=mysql_init(nullptr);
}

MySQL::~MySQL()
{
    if(_conn!=nullptr)
    {   //释放资源
        mysql_close(_conn);
    }
}

bool MySQL::connect()
{   //mysql_real_connect函数用于建立与MySQL数据库的连接，返回一个指向MYSQL对象的指针，如果连接成功则返回该指针，如果连接失败则返回NULL，参数包括MYSQL对象的指针、主机地址、用户名、密码、数据库名称、端口号、Unix套接字路径和客户端标志等，通常在调用mysql_init函数初始化MYSQL对象后，需要调用mysql_real_connect函数来建立与MySQL数据库的连接，以便后续的数据库操作。
    MYSQL *p = mysql_real_connect(_conn, server.c_str(), user.c_str(), password.c_str(), dbname.c_str(), 3306, nullptr, 0);
    if (p != nullptr)
    {
        //C/C++代码默认的编码字符是ASCII码,如果不设置,从MySQL上拉下来的中文显示?
        mysql_query(_conn, "set names utf8mb4");//utf8mb4
        LOG_INFO<<"connect mysql success!";
    }
    else
    {
        LOG_INFO<<"connect mysql failed!";
    }
    return p != nullptr;
}

//更新操作，增删改
bool MySQL::update(std::string sql)
{   //mysql_query函数用于执行SQL语句，返回0表示成功，非0表示失败，参数是一个MYSQL连接对象的指针和一个SQL语句字符串，通常在执行增删改等更新操作时需要调用mysql_query函数来执行相应的SQL语句，以便对数据库进行修改，例如可以通过mysql_query(_conn,"INSERT INTO users (name, age) VALUES ('Alice', 30)")来插入一条新的用户记录，或者通过mysql_query(_conn,"UPDATE users SET age = 31 WHERE name = 'Alice'")来更新用户的年龄等。如果执行SQL语句失败，可以通过mysql_error函数来获取错误信息，以便进行调试和修复。
    if(mysql_query(_conn,sql.c_str()))
    {   
        // 输出 SQL 和 MySQL 错误信息，便于定位原因
        LOG_INFO<<__FILE__<<":"<<__LINE__<<":"<<sql<<" 更新失败, error="<<mysql_error(_conn);
        return false;
    }
    return true;
}

//查询操作，返回结果集
//MYSQL_RES是一个专门用来存储查询语句结果集的结构体
MYSQL_RES*MySQL::query(std::string sql)
{   
    if(mysql_query(_conn,sql.c_str()))
    {
        LOG_INFO<<__FILE__<<":"<<__LINE__<<":"<<sql<<"查询失败";
        return nullptr;
    }
    //mysql_store_result函数用于获取查询结果集，返回一个指向MYSQL_RES结构体的指针，如果查询失败或者没有结果集则返回NULL，参数是一个MYSQL连接对象的指针，通常在执行完查询操作后需要调用mysql_store_result函数来获取查询结果，以便后续的处理和使用，例如可以通过mysql_fetch_row函数来逐行获取结果集中的数据，或者通过mysql_num_rows函数来获取结果集中的行数等。
    return mysql_store_result(_conn);
}

MYSQL* MySQL::getConnection()
{
    return _conn;
}