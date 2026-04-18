#include"groupmodel.hpp"
#include"db.h"

///创建群组
bool GroupModel::createGroup(Group&group)
{
    //1.组装sql语句
    char sql[1024]={0};
    sprintf(sql,"insert into AllGroup(groupname,groupdesc) values('%s','%s')",
            group.getName().c_str(),group.getDesc().c_str());

    MySQL mysql;
    if(mysql.connect())
    {
        if(mysql.update(sql))
        {
            group.setId(mysql_insert_id(mysql.getConnection()));
            return true;
        }
    }

    return false;

}

//加入群组（检查群是否存在后插入，返回是否成功）
bool GroupModel::addGroup(int userid,int groupid,std::string role)
{
    // 先检查 AllGroup 中是否存在该 groupid
    char checkSql[256] = {0};
    sprintf(checkSql, "select id from AllGroup where id=%d", groupid);

    char insertSql[1024] = {0};
    sprintf(insertSql, "insert into GroupUser (groupid, userid, grouprole) values(%d, %d, '%s')",
            groupid, userid, role.c_str());

    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES* res = mysql.query(checkSql);
        if (res == nullptr)
        {
            // 查询失败或群不存在
            return false;
        }
        bool exists = (mysql_num_rows(res) > 0);
        mysql_free_result(res);
        if (!exists)
        {
            return false;
        }

        // 群存在，先检查用户是否已经是该群成员
        char existSql[256] = {0};
        sprintf(existSql, "select userid from GroupUser where groupid=%d and userid=%d", groupid, userid);
        MYSQL_RES* res2 = mysql.query(existSql);
        if (res2 != nullptr)
        {
            bool already = (mysql_num_rows(res2) > 0);
            mysql_free_result(res2);
            if (already)
            {
                // 已经在群里，视为成功
                return true;
            }
        }

        // 否则执行插入并返回结果
        return mysql.update(insertSql);
    }

    return false;

}

// 查询用户所在群组信息
vector<Group> GroupModel::queryGroups(int userid)
{
    /*
        1. 先根据userid在groupuser表中查询出该用户所属的群组信息
        2. 在根据群组信息，查询属于该群组的所有用户的userid，并且和user表进行多表联合查询，查出用户的详细信息
    */
    char sql[1024] = {0};
    sprintf(sql, "select a.id,a.groupname,a.groupdesc from AllGroup a inner join \
                 GroupUser b on a.id = b.groupid where b.userid=%d",
            userid);

    vector<Group> groupVec;

    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            // 查出userid所有的群组信息
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                Group group;
                group.setId(atoi(row[0]));
                group.setName(row[1]);
                group.setDesc(row[2]);
                groupVec.push_back(group);
            }
            mysql_free_result(res);
        }
    }

    // 查询群组的用户信息
    for (Group &group : groupVec)
    {
        sprintf(sql, "select a.id,a.name,a.state,b.grouprole from User a \
                     inner join GroupUser b on b.userid = a.id where b.groupid=%d",
                group.getId());

        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                GroupUser user;
                user.setId(atoi(row[0]));
                user.setName(row[1]);
                user.setState(row[2]);
                user.setRole(row[3]);
                group.getUsers().push_back(user);
            }
            mysql_free_result(res);
        }
    }

    return groupVec;
}

// 根据指定的groupid查询群组用户id列表，除userid自己，主要用户群聊业务给群组其它成员群发消息
vector<int> GroupModel::queryGroupUsers(int userid, int groupid)
{
    char sql[1024] = {0};
    sprintf(sql, "select userid from GroupUser where groupid = %d and userid != %d",
            groupid, userid);

    vector<int> idVec;
    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                idVec.push_back(atoi(row[0]));
            }
            mysql_free_result(res);
        }
    }
    return idVec;//群中用户的id

}