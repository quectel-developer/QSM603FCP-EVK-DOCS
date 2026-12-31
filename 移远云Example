# QSM603FCP 移远云 Demo 使用说明

- 工程：`QSM603FCPR01A01_OCPU_QTH`
- 板卡：QSM603FCP EVK（MT8371 + QSM603FCP，Ubuntu 24.04，板载 EC200A 4G 模组）
- 源码：`qth_app/Qth_cloudDemo.c`
- 产物：`.output/qth_demo.bin`（WiFi/BLE 与 4G 共用同一个可执行文件）

## 1. 编译

### 1.1 板端编译

```sh
cd <工程目录>
make DEMO
```

产物：

- `.output/qth_demo.bin`（同时更新 `.output/qth_linux.bin`）

首次在 aarch64 板上执行 `make` 时，会自动解压工具链到 `/opt/gcc`，等待其完成即可。

### 1.2 主机交叉编译（x86_64 开发机）

需要带 glibc ≥ 2.39 sysroot 的 `aarch64-linux-gnu-gcc`（`qthsdk/extdeps` 为 Ubuntu 24.04 库）。

```sh
cd <工程目录>
# PATH 中已有可用的 aarch64-linux-gnu-gcc 时：
make DEMO -j"$(nproc)"

# 使用本机临时交叉环境（/tmp/cross-bin）时：
PATH=/tmp/cross-bin:$PATH make DEMO -j"$(nproc)"
```

### 1.3 编译时配置（可选）

| 宏 | 默认值 | 说明 |
|---|---|---|
| `DEMO_PK` | `"p11AkT"` | 产品 ProductKey（WiFi、4G 共用） |
| `DEMO_PS` | `"dkpsWWRrbFFqbGR4"` | 产品 ProductSecret（WiFi、4G 共用） |
| `DEMO_WIFI_SSID` | `""` | 预置 WiFi 名称（仅 `--wifi`）；为空则进入 BLE 配网 |
| `DEMO_WIFI_PWD` | `""` | 预置 WiFi 密码（仅 `--wifi`） |
| `DEMO_WIFI_MCC` | `0` | WiFi 国家码，`0` = 默认（中国） |
| `DEMO_DPID_SWITCH` | `1` | 物模型数据点 ID（bool 开关） |
| `DEMO_REPORT_INTERVAL_MS` | `30000` | 连云后定时上报周期（毫秒） |

通过 `EXTRA_CFLAGS` 覆盖，例如：

```sh
# 预置 WiFi 账号密码（无需 App 配网）
make DEMO EXTRA_CFLAGS='-DDEMO_WIFI_SSID=\"MyWiFi\" -DDEMO_WIFI_PWD=\"12345678\"'

# 更换产品 PK/PS
make DEMO EXTRA_CFLAGS='-DDEMO_PK=\"你的PK\" -DDEMO_PS=\"你的PS\"'
```

也可直接修改 `qth_app/Qth_cloudDemo.c` 开头的宏默认值后重新 `make DEMO`。每次改宏后直接重新执行 `make DEMO` 即可（会自动重编 `Qth_cloudDemo.o`）。

## 2. 运行

### 2.1 命令行参数

| 参数 | 作用 |
|---|---|
| `--wifi` / `-w` | WiFi + BLE 配网上云 |
| `--4g` / `-l` / `--lte` | 4G 上云（需先系统拨号 4G） |
| `--help` / `-h` | 打印用法并退出（退出码 0） |
| 无参数 / 未知参数 | 打印用法/错误并退出（退出码 1） |

### 2.2 运行前通用检查

保持 `.output/` 与 `qthsdk/extdeps` 的相对位置，在 `.output/` 下运行二进制；若已拷到别处，需要设置 `LD_LIBRARY_PATH`：

```sh
chmod +x .output/qth_demo.bin
ldd .output/qth_demo.bin | grep 'not found' || echo "libs OK"

# 若提示缺库：
export LD_LIBRARY_PATH=$PWD/qthsdk/extdeps/usr/lib/aarch64-linux-gnu:$LD_LIBRARY_PATH
```

重置配置（配置文件生成在运行时所在的当前工作目录，如工程根目录或 `.output/`）：

```sh
rm -f qth_config.bin qth_config_BAK.bin
```

确认能访问外网（DNS 可解析、TCP 8886 可通 `iot-south.quectelcn.com`）：

```sh
ping -c 3 www.baidu.com
```

### 2.3 WiFi + BLE 模式

运行前确认：

- 使用 `root` / `sudo` 运行（需要写 `/etc/wpa_supplicant.conf`、调用 `wpa_cli`）
- 存在无线接口 `wlan0`：`ip link show wlan0`
- 已安装 `wpa_supplicant`、`wpa_cli`：`which wpa_cli`
- 蓝牙服务正常：`bluetoothd` 已运行，存在 `/sys/class/bluetooth/hci0`（EVK 可用 `skwbt` 启停）
- 能访问外网

运行：

```sh
cd <工程目录>
sudo ./.output/qth_demo.bin --wifi
```

- 未预置 WiFi 且无已保存配网信息时：进入 BLE 配网，用移远 QuecThing App 按产品（默认 PK `p11AkT`，即编译时的 `DEMO_PK`）下发 WiFi SSID/密码。
- 已预置 `DEMO_WIFI_SSID` / `DEMO_WIFI_PWD` 时：直接连接 WiFi 并连云。
- `Ctrl+C` 退出。

正常日志：

```text
[wifi] mode=--wifi, create demo thread
[wifi] set product info ret:0
[wifi] set server ret:0
[wifi] wifi info empty, use BLE provisioning     # 预置 SSID 时为: [wifi] set wifi ssid:<SSID> ret:0
[wifi] Qth_devStart ret:0
[wifi] event WIFI_CONNECT, result:0
[wifi] event DMP_CONNECT, result:0
[wifi] cloud connected, report first data point
[wifi] report DP1=1, ret:0, pkgId:<id>
[wifi] send cb, pkgId:<id> result:1
```

之后每 30 秒上报一次 `DP1`；云端写入时打印 `[wifi] cloud write DP1 = <0|1>`，云端读取时返回当前 `DP1` 值。

### 2.4 4G 模式

运行前确认：

- 已插入 SIM 卡、接好 4G 天线
- EC200A 已识别：`ls /dev/ttyUSB*` 中应有 AT 口 `/dev/ttyUSB2`
- 系统已完成 4G 拨号，默认路由指向 4G 网卡

拨号与检查：

```sh
# 1) EC200A 拨号
sudo sh -c "printf 'AT+QNETDEVCTL=1,1,1\r' > /dev/ttyUSB2"

# 2) 等待约 5~15 秒后检查网络
ip -br addr
ip route
ping -c 3 www.baidu.com
```

若默认路由未指向 4G 网卡：

```sh
sudo ip route replace default dev <4G网卡名>
```

运行（不需要 root，不依赖 WiFi/蓝牙）：

```sh
cd <工程目录>
./.output/qth_demo.bin --4g
```

板子重启后需要重新拨号；可把 `AT+QNETDEVCTL=1,1,1` 拨号命令放入开机脚本或 systemd 服务。

正常日志：

```text
[4g] mode=--4g, create demo thread
[4g] set product info ret:0
[4g] set server ret:0
[4g] set curr pdp LTE/1 ret:0
[4g] Qth_coreStart ret:0
[4g] Qth_dmpConnect ret:0
[4g] event DMP_CONNECT, result:0
[4g] cloud connected, report first data point
[4g] report DP1=1, ret:0, pkgId:<id>
[4g] send cb, pkgId:<id> result:1
```

之后每 30 秒上报一次 `DP1`；云端读写行为与 WiFi 模式一致（日志前缀为 `[4g]`）。

### 2.5 云端查看数据

- 移远开发者中心：<https://iot.quectelcn.com/>
- 手机 App：移联万物（QuecThing），绑定设备后查看/控制 `DP1`

## 3. 常见问题排查

| 现象 | 处理方法 |
|---|---|
| 提示 `Error: please specify mode: --wifi or --4g` | 运行时必须加 `--wifi` 或 `--4g` |
| `wlan0 MISSING` / `wpa_supplicant MISSING` | 检查无线驱动/接口是否存在，安装 `wpa_supplicant`（含 `wpa_cli`） |
| 日志停在轮询 `/sys/class/bluetooth/hci0` | 启动蓝牙服务，确认 `bluetoothd` 运行且存在 `hci0`（EVK 可运行 `skwbt`） |
| `WIFI_CONNECT` 一直不出现 | 检查 SSID/密码与信号；删除 `qth_config.bin`、`qth_config_BAK.bin` 后重试 |
| `DMP_CONNECT` 失败或连不上 | 检查 `ping`、DNS、`iot-south.quectelcn.com:8886` 出网、系统时间（`date`） |
| `DMP_CONNECT result:-5890`（日志 `dmpCode:10429`） | 到开发者中心“资源管理 → 激活码管理”给产品（PK `p11AkT`）分配激活码后重试 |
| 没有 `/dev/ttyUSB2` | 检查 SIM 卡、天线、模组枚举：`lsusb`、`dmesg \| grep -i usb`、`ls /dev/ttyUSB*` |
| `AT+QNETDEVCTL=1,1,1` 无反应 | 用 `sudo` 写 `/dev/ttyUSB2`，确认串口未被其他程序占用 |
| 拨号后 `ping` 不通 | `ip route` 确认默认路由走 4G 网卡；检查 `/etc/resolv.conf` |
| 运行报缺共享库（如 `libgio-2.0.so.0`） | 保留 `.output/` 与 `qthsdk/extdeps` 相对目录，或设置 `LD_LIBRARY_PATH` |
| 改宏后行为未变 | 重新执行 `make DEMO`；必要时删除 `qth_config.bin`、`qth_config_BAK.bin` 后重跑 |
| 重定向/管道运行看不到日志 | 在终端直接运行，或用 `stdbuf -oL` / `script -qec "..."` |
| 板子重启后 4G 不能自动上云 | 重新执行拨号命令，或将拨号命令写入开机脚本/systemd 服务 |

## 4. 文件速查

| 文件 / 路径 | 说明 |
|---|---|
| `qth_app/Qth_cloudDemo.c` | Demo 源码（WiFi/BLE + 4G） |
| `.output/qth_demo.bin` | `make DEMO` 生成的二进制 |
| `.output/qth_linux.bin` | 最近一次构建的目标产物（`make DEMO` 时与 `qth_demo.bin` 相同） |
| `qth_config.bin` / `qth_config_BAK.bin` | 运行时配置（在当前工作目录生成），删除后重置 |
| `qthsdk/extdeps/` | 运行期依赖库 |
