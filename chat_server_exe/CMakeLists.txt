#最低的版本要求
cmake_minimum_required(VERSION 3.10)
project(chat_server_exe)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)# 必须用c++17标准编译 ON是强制要求使用C++17标准编译，否则会报错，OFF是允许使用更高版本的C++标准编译，但不允许使用低于C++17的标准编译
set(CMAKE_CXX_EXTENSIONS OFF)# OFF表示不使用编译器特定的扩展，保持代码的可移植性, ON表示允许使用编译器特定的扩展，可能会导致代码在不同编译器之间不兼容

#开启编译优化(Release模式更快),Debug模式更慢但是更适合调试
set(CMAKE_BUILD_TYPE Release)

#头文件搜索路径
#1.项目自己的头文件(如果后续加.h文件放在这)
#2.muduo_install的头文件的路径(编译muduo库生成的)
include_directories(
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/muduo/muduo_install/include
)

#库文件搜索路径(muduo的静态库位置)
link_directories(
    ${PROJECT_SOURCE_DIR}/muduo/muduo_install/lib
)

#遍历当前目录下的所有.cpp文件 并保存到SRC_LIST变量中
#aux_source_directory(. SRC_LIST) 现在不需要了，因为我们只有一个源文件，直接指定就行了，以后如果有多个源文件再用这个命令

#生成可执行文件
add_executable(muduotxt test_muduo_serve.cpp)

# 链接依赖库：muduo核心库 + 线程库（必须加pthread，否则编译报错） 前面那些链接是只知道了路径，但是没有告诉编译器要链接哪个库，这里就是告诉编译器要链接哪个库了，链接库的顺序也很重要，必须先链接muduo库，再链接pthread库，否则会报错undefined reference to `pthread_create'等错误
target_link_libraries(muduotxt
    muduo_net#muduo网络库
    muduo_base#muduo基础库
    pthread#线程库
)