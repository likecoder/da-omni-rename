# 编译器设置
CXX = g++
CXXFLAGS = -std=c++17 -Iinclude

# 链接器设置
LDFLAGS = -luuid

# 源文件和目标文件
SOURCES = src/FileRenamer.cpp src/main.cpp
OBJECTS = $(SOURCES:.cpp=.o)
EXECUTABLE = omni-rename

# 默认目标
all: $(EXECUTABLE)

# 链接可执行文件
$(EXECUTABLE): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(EXECUTABLE) $(LDFLAGS)

# 编译源文件为目标文件
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 清理目标文件和可执行文件
clean:
	rm -f $(OBJECTS) $(EXECUTABLE)

# 安装可执行文件
install:
	cp $(EXECUTABLE) /usr/local/bin

.PHONY: all clean install
