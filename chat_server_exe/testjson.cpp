#include<iostream>
#include<nlohmann/json.hpp>//json库头文件
using json = nlohmann::json;//json库命名空间
#include<vector>
#include<string>
#include<map>

//json序列化示例1
std::string func01()
{
    json js;//无序的相当于map或是python中的dict
    js["msg_type"]=2;
    js["from"]="zhangsan";
    js["to"]="lisi";
    js["msg"]="hello, lisi, this is zhangsan";

    std::string send_buf=js.dump();//序列化

    std::cout<<js<<std::endl;
    std::cout<<send_buf.c_str()<<std::endl;

    return send_buf;
}

//json序列化示例2
std::string func02()
{
    json js;
    js["id"]={1,2,3,4,5};
    js["name"]="zhangsan";
    js["msg"]["zhangsan"]="hello, zhangsan";
    js["msg"]["lisi"]="hello, lisi";
    //上面等于下面这句一次性添加数组对象
    js["msg"]={{"zhangsan","hello, zhangsan"},{"lisi","hello, lisi"}};
    std::cout<<js<<std::endl;
    return js.dump();//dump函数将json对象序列化成string字符串

}

//json序列化示例3
std::string func03()
{
    json js;

    //直接序列化一个vector对象
    std::vector<int> vec={1,2,3,4,5};
    js["vec"]=vec;
    std::cout<<js<<std::endl;
   

    //直接序列化一个map对象
    std::map<std::string,int> m;
    m["zhangsan"]=100;
    m["lisi"]=90;
    js["map"]=m;
    std::cout<<js<<std::endl;

    std::string send_buf=js.dump();//json对象序列化成字符串
    std::cout<<send_buf.c_str()<<std::endl;//json对象序列化成字符串
     return js.dump();

}




int main()
{

    std::string recvBuf=func01();
    //数据的反序列化
    json jsbuf=json::parse(recvBuf.c_str());//传string或是char*都行，json库会自动识别
    std::cout<<jsbuf["msg_type"]<<std::endl;
    std::cout<<jsbuf["from"]<<std::endl;
    std::cout<<jsbuf["to"]<<std::endl;
    std::cout<<jsbuf["msg"]<<std::endl;
    
    std::string recvBuf2=func02();
    json jsbuf2=json::parse(recvBuf2.c_str());
    std::cout<<jsbuf2<<std::endl;

    std::string recvBuf3=func03();
    json jsbuf3=json::parse(recvBuf3.c_str());
    std::cout<<jsbuf3<<std::endl;

    return 0;
}