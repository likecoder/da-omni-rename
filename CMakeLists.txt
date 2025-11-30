cmake_minimum_required(VERSION 3.14)
project(OmniRename)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加可执行文件
add_executable(OmniRename
    src/main.cpp
    src/OmniRename.cpp
    src/FileScanner.cpp
    src/RenameRules.cpp
    src/RenameEngine.cpp
)

# 添加包含目录
target_include_directories(OmniRename PRIVATE include)

# 检查操作系统并添加特定的编译选项
if(WIN32)
    # Windows 特定设置
    target_compile_definitions(OmniRename PRIVATE _WIN32_WINNT=0x0601)
    # 确保 std::filesystem 可用
    if(MSVC)
        target_link_libraries(OmniRename PRIVATE stdc++fs)
    endif()
elseif(UNIX AND NOT APPLE)
    # Linux 特定设置
    target_link_libraries(OmniRename PRIVATE stdc++fs)
elseif(APPLE)
    # macOS 特定设置
    # macOS 的 Clang 默认支持 std::filesystem
endif()

# 设置输出目录
set_target_properties(OmniRename PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 为调试模式添加调试信息
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    if(MSVC)
        target_compile_options(OmniRename PRIVATE /Zi)
        target_link_options(OmniRename PRIVATE /DEBUG)
    else()
        target_compile_options(OmniRename PRIVATE -g)
    endif()
endif()

# 安装配置
install(TARGETS OmniRename
    RUNTIME DESTINATION bin
)
