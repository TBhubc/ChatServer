# Install script for directory: /home/ytb/code/projects/chat_server_exe/muduo/muduo/base

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/home/ytb/code/projects/chat_server_exe/muduo/muduo_install")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/usr/bin/objdump")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "/home/ytb/code/projects/chat_server_exe/muduo/build/lib/libmuduo_base.a")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/muduo/base" TYPE FILE FILES
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/AsyncLogging.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Atomic.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/BlockingQueue.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/BoundedBlockingQueue.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Condition.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/CountDownLatch.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/CurrentThread.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Date.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Exception.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/FileUtil.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/GzipFile.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/LogFile.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/LogStream.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Logging.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Mutex.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/ProcessInfo.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Singleton.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/StringPiece.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Thread.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/ThreadLocal.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/ThreadLocalSingleton.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/ThreadPool.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/TimeZone.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Timestamp.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/Types.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/WeakCallback.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/copyable.h"
    "/home/ytb/code/projects/chat_server_exe/muduo/muduo/base/noncopyable.h"
    )
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for each subdirectory.
  include("/home/ytb/code/projects/chat_server_exe/muduo/build/muduo/base/tests/cmake_install.cmake")

endif()

