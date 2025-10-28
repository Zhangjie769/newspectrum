本程序在linux(ubuntu)系统下使用。
执行的环境需要python3,c++,cmake,fftw3. vscode,g++编译器
```
sudo apt update
sudo apt instal build-essential cmake g++ git
sudo apt install libfftw3-dev libfftw3-3 libfftw3-threads3
```

在
# 1️⃣ 生成构建目录
mkdir -p build
cd build

# 2️⃣ 用 CMake 生成 Makefile
cmake ..

# 3️⃣ 编译
cmake --build . -j

# 4️⃣ 运行程序
./au4level



sudo python3 scripts/plot.py         //如果不需要权限就去掉sudo