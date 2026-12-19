# jmuSupplicant

[![License](https://img.shields.io/crates/l/rustc-serialize.svg)](https://raw.githubusercontent.com/ShanQincheng/jmuSupplicant/master/LICENSE)

- 本项目基于jmuSupplicant修改完成，适用于常熟理工学院校园网认证。
- 感谢原作者提供源代码
- padavan固件下使用不是很稳定，尽量使用op。
- 学校现在不断网了，路由器绝佳选择

# 编译（以Unbuntu 18.04LTS为例）

## 安装所需依赖

> ```bash
> build-essential bison flex zlib1g-dev libncurses5-dev subversion quilt intltool ruby fastjar unzip gawk autogen autopoint
> ```

## 安装libpcap库和cmake工具

- 自行安装

## 普通编译

```bash
git clone https://github.com/MiChuancey/jmuSupplicant.git
cd jmuSupplicant
mkdir build
cd build
cmake ../
make
```

之后可以在 ```build/bin``` 目录下找到 jmuSupplicant 的可执行文件。

## 交叉编译---方法一（麻烦）

交叉编译需要先编译 libpcap ，之后再编译 jmuSupplicant。下面以交叉编译到 ar71xx 路由器为例：(以下代码中的一些参数需要根据你的实际情况做相应的修改，仅供参考)

### 获取目标设备的交叉编译工具链

从 [https://downloads.openwrt.org/](https://downloads.openwrt.org/) 上面下载目标设备的交叉编译工具链。例如 ar71xx 芯片的工具链下载地址为：[https://downloads.openwrt.org/releases/18.06.0/targets/ar71xx/generic/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64.tar.xz](https://downloads.openwrt.org/releases/18.06.0/targets/ar71xx/generic/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64.tar.xz)

(若下载缓慢，可以到[清华大学镜像源](https://mirrors.tuna.tsinghua.edu.cn/lede/)以及[中国科学技术大学镜像源](https://mirrors.ustc.edu.cn/lede/)下载相应工具链)

```bash
wget https://downloads.openwrt.org/releases/18.06.0/targets/ar71xx/generic/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64.tar.xz
tar xvJf openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64.tar.xz
```

### 配置环境变量

环境变量中的具体路径以及参数要根据你的实际情况做相应的修改，以下代码仅供参考：

```bash
export PATH=$PATH:/home/xxx/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64/staging_dir/toolchain-mips_24kc_gcc-7.3.0_musl/bin
export CC=mips-openwrt-linux-gcc
export CPP=mips-openwrt-linux-cpp
export GCC=mips-openwrt-linux-gcc
export CXX=mips-openwrt-linux-g++
export RANLIB=mips-openwrt-linux-ranlib
export LC_ALL=C
export LDFLAGS="-static"
export CFLAGS="-Os -s"
export STAGING_DIR=/home/xxx/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64/staging_dir/toolchain-mips_24kc_gcc-7.3.0_musl
```

### 交叉编译 libpcap

```bash
wget http://www.tcpdump.org/release/libpcap-1.9.0.tar.gz
tar zxvf libpcap-1.9.0.tar.gz
cd libpcap-1.9.0
./configure --host=mips-linux --with-pcap=linux
make
```

如果交叉编译 libpcap 的过程中遇到错误，不用担心，这里我们只需要用到 ```libpcap.a``` ，编译后能得到该文件即可。之后将该文件以及 libpcap 的相关头文件复制到工具链的目录中：

```bash
cp libpcap.a /home/xxx/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64/staging_dir/toolchain-mips_24kc_gcc-7.3.0_musl/lib
cp pcap.h /home/xxx/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64/staging_dir/toolchain-mips_24kc_gcc-7.3.0_musl/include
cp -r pcap /home/xxx/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64/staging_dir/toolchain-mips_24kc_gcc-7.3.0_musl/include
```

### 交叉编译 jmuSupplicant

```bash
git clone https://github.com/MiChuancey/jmuSupplicant.git
cd jmuSupplicant
mkdir build
cd build
cmake ../ -DCMAKE_FIND_ROOT_PATH=/home/xxx/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64/staging_dir/toolchain-mips_24kc_gcc-7.3.0_musl -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY -DCMAKE_C_COMPILER=/home/xxx/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64/staging_dir/toolchain-mips_24kc_gcc-7.3.0_musl/bin/mips-openwrt-linux-gcc
make
```

之后可以在 ```build/bin``` 目录下找到 jmuSupplicant 的可执行文件。

## 交叉编译---方法二（推荐）

> 说明：编译方法来自[大神的项目](https://github.com/openjmu/jmuSupplicant-OpenWrt-ipk)我只是个搬运工
>
> 说下具体的交叉编译方法

### 1 安装好Ubuntu18.04 LTS 并安装开头所述的依赖

> ```bash
> build-essential bison flex zlib1g-dev libncurses5-dev subversion quilt intltool ruby fastjar unzip gawk autogen autopoint
> ```

### 2 下载并解压openwrt的SDK包

从 [https://downloads.openwrt.org/](https://downloads.openwrt.org/) 上面下载目标设备的交叉编译工具链。例如 ar71xx 芯片的工具链下载地址为：[https://downloads.openwrt.org/releases/18.06.0/targets/ar71xx/generic/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64.tar.xz](https://downloads.openwrt.org/releases/18.06.0/targets/ar71xx/generic/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64.tar.xz)

(若下载缓慢，可以到[清华大学镜像源](https://mirrors.tuna.tsinghua.edu.cn/lede/)以及[中国科学技术大学镜像源](https://mirrors.ustc.edu.cn/lede/)下载相应工具链)

```bash
wget https://downloads.openwrt.org/releases/18.06.0/targets/ar71xx/generic/openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64.tar.xz
tar xvJf openwrt-sdk-18.06.0-ar71xx-generic_gcc-7.3.0_musl.Linux-x86_64.tar.xz
```

### 3 为加速编译过程，考虑更改op源的方法

> 参考链接：https://www.cnblogs.com/yaozuopan/p/12840424.html

**1、 先把 `openwrt` 源码克隆到本地**

`https://gitee.com/harvey520/openwrt.git` 每天自动从官方源拉取更新一次，不会存在更新不及时问题

```powershell
git clone https://gitee.com/harvey520/openwrt.git
```

**2、修改 `openwrt` 源码目录的 `feeds.conf.default` 文件中的镜像源**

- 将 `https://git.openwrt.org/feed/packages.git` 改为 `https://gitee.com/harvey520/packages.git`
- 将 `https://git.openwrt.org/project/luci.git` 改为 `https://gitee.com/harvey520/luci.git`
- 将 `https://git.openwrt.org/feed/routing.git` 改为 `https://gitee.com/harvey520/routing.git`
- 将 `https://git.openwrt.org/feed/telephony.git` 改为 `https://gitee.com/harvey520/telephony.git`

`https://gitee.com/harvey520` 中的镜像源每天自动从官方源更新一次，不会存在过期或更新不及时问题

**3、提前下载依赖库源码放到 `openwrt` 源码目录中**
`国内惟一仓库，只此一家，别无分号`

进入 `openwrt` 源码目录中，执行以下命令

```powershell
git clone https://e.coding.net/yao7778899/openwrt-dependent-dl.git dl
# 依赖库源码总计约850M
```

**4、开始编译**

> 先切换到sdk目录中，将Make file下载到package目录中

```powershell
git clone https://github.com/MiChuancey/jmuSupplicant-OpenWrt-ipk package/jmusupplicant
```

> 执行编译

```powershell
./scripts/feeds update -a
./scripts/feeds install -a
make menuconfig  #选择要编译的包 Network -> [M]jmusupplicant
# 开始编译
make package/jmusupplicant/compile V=99
```

**4、安装**

编译完成后在 `bin/packages/xxxx/base`目录中会生成两个文件：

`jmusupplicant_1.0-1_mipsel_24kc.ipk`

`libpcap_1.9.1-1_mipsel_24kc.ipk`

将这两个文件上传到路由器中进行安装

```powershell
opkg install jmusupplicant_1.0-1_mipsel_24kc.ipk libpcap_1.9.1-1_mipsel_24kc.ipk
```

大功告成！

# 使用说明

可以通过```--help```参数来获取程序运行帮助，下面举例两种使用情况：

## 正常使用

- 使用以下指令进行锐捷认证：

  ```bash
  ./jmu -u 学号 -p 密码 -s0(教育网接入)1(联通宽带接入)2(移动宽带接入)3(电信宽带接入) -b
  ```

- 程序输出锐捷认证信息，或显示 login success， 则认证成功。

## 自动重认证与诊断

认证成功后程序持续监听 EAP 报文，按 20 秒间隔发送心跳。收到新的 Identity 或 MD5 Challenge 请求时直接响应。收到 EAP Failure、认证步骤超时（10 秒）、收发失败或网卡暂时不可用时，关闭旧会话，刷新接口信息后重新认证。

- 首次登录最多尝试 6 次。成功上线后持续重试，等待时间从 10 秒开始翻倍，最长 180 秒，认证成功后重置。
- 普通重试保留服务名、手动指定的 IP 和掩码。原有 `-n` 模式仍会在第一次成功后切换到联通并读取接口地址。
- 每 30 秒通过认证接口尝试连接 223.5.5.5 和 119.29.29.29 的 TCP 53 端口，超时 3 秒，不发送 DNS 查询或账号信息。任意一个连接成功即视为可达。至少成功过一次后，连续 3 轮失败才触发重认证，两次由探测触发的重认证至少相隔 180 秒。
- 若认证网卡与互联网出口不同，或校园网对这些地址有特殊访问策略，可加 `--no-probe` 关闭外网探测。EAP 监听和收发失败恢复仍然启用。探测目标可达不代表所有互联网服务都正常。
- 当前报文构造支持用户名最多 24 字节、密码最多 39 字节。超长输入会在启动时提示并退出。

在 OpenWrt 上查看恢复日志：

```sh
logread -f | grep jmusupplicant
```

出现 `EAP Failure` 表示收到服务器下线消息，`WAN connectivity lost` 表示外网探测持续失败。后续出现 `reauthentication success` 表示重新认证成功。

在有 eth0 网卡、C 编译器、CMake 和 libpcap 开发包的 Linux 环境中，从仓库根目录执行 `sh tests/run.sh` 可运行构建及模拟测试。测试使用虚拟认证数据，不连接校园网。

# 已测试稳定运行的设备

- 计算机：
  - Ubuntu 18.04
- 路由器：
  - MT7621
  - MT7620

# License

Apache version 2.0