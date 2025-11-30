cmake_minimum_required(VERSION 3.15)

# 项目名称和版本
project(OmniRename VERSION 1.0)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 查找必要的库
find_package(Threads REQUIRED)

# 检查是否需要链接libuuid库（用于生成UUID）
if(UNIX)
    find_library(UUID_LIBRARY uuid)
    if(NOT UUID_LIBRARY)
        message(FATAL_ERROR "libuuid not found")
    endif()
endif()

# 包含头文件目录
include_directories(include)

# 源文件列表
set(SOURCES
    src/OmniRename.cpp
    src/OmniRenameImpl.cpp
    main.cpp
)

# 创建可执行文件
add_executable(omni-rename ${SOURCES})

# 链接必要的库
target_link_libraries(omni-rename Threads::Threads)

if(UNIX)
    target_link_libraries(omni-rename ${UUID_LIBRARY})
endif()

# 安装目标
install(TARGETS omni-rename DESTINATION bin)

# 生成打包配置
set(CPACK_PACKAGE_NAME "OmniRename")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Omni-Rename - 全能批量文件重命名系统")
set(CPACK_PACKAGE_CONTACT "your-email@example.com")

# 选择打包生成器
if(WIN32)
    set(CPACK_GENERATOR "NSIS")
    set(CPACK_NSIS_PACKAGE_NAME "OmniRename")
    set(CPACK_NSIS_CONTACT "your-email@example.com")
    set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com/your-username/omni-rename")
elseif(UNIX)
    set(CPACK_GENERATOR "DEB;RPM")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "your-name")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libuuid1")
endif()

include(CPack)
