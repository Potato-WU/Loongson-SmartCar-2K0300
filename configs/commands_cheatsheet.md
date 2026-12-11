# 龙芯 2K0300 智能车常用调试与部署指令速查

> 说明：以下 IP、用户名与目录路径为典型板端/交叉编译环境示例，请按实际开发板网络与部署目录调整。

## 1. 开发板连接与文件传输

```bash
# 连接小车终端
ssh root@192.168.1.3

# 将交叉编译后的单文件二进制传到板端
scp output/smartcar root@192.168.1.3:/home/root/smartcar/

# 传输内核压缩包或交叉编译工具链（按需）
scp LS2K0300-linux-4.19-main.zip root@192.168.1.3:/home/root/
scp loongson-gnu-toolchain-8.3-x86_64-loongarch64-linux-gnu-rc1.6.tar.xz root@192.168.1.3:/home/root/
```

## 2. 小车端启动

```bash
cd /home/root/smartcar
chmod +x smartcar
./smartcar
```

## 3. OpenCV 4.10 单文件交叉编译（Ubuntu / Linux 构建机）

```bash
chmod +x *.sh
./build_all.sh
```

如需单独构建工程（OpenCV 4.10 已编译完成时）：

```bash
./03_build_project.sh
```

## 4. 传统 CMake 构建方式（参考）

```bash
rm -rf build
mkdir build && cd build
cmake ..
make -j$(nproc)
```

## 5. 交叉编译工具链环境变量与内核编译参考

```bash
tar xvf loongson-gnu-toolchain-8.3-x86_64-loongarch64-linux-gnu-rc1.6.tar.xz
export PATH=/path/to/loongson-gnu-toolchain-8.3-x86_64-loongarch64-linux-gnu-rc1.6/bin:$PATH

loongarch64-linux-gnu-c++ -v
loongarch64-linux-gnu-c++ --version

# 内核编译示例
make vmlinux ARCH=loongarch CROSS_COMPILE=loongarch64-linux-gnu- -j$(nproc)
```

## 6. 虚拟机网卡重新获取 DHCP 地址（Ubuntu 调试网络参考）

```bash
sudo dhclient -r ens33
sudo dhclient ens33
```
