# MTK Neuron Runtime V2 Linux C++ Demo 说明

> 适用目录：`Demo-C++/Linux`

## 1. 概述

本目录是 MediaTek Neuron Runtime V2 在 **aarch64 Linux** 平台上的 C++ 部署示例，包含两个部分：

| 目录 | 说明 |
| --- | --- |
| `yolov8/` | 基于 Neuron Runtime V2 的 YOLOv8n 目标检测示例。使用 OpenCV 读取并预处理图像，通过 `dlopen` 动态加载 Neuron Runtime 动态库，完成 DLA 模型加载、推理、YOLOv8 后处理（阈值过滤、NMS）和检测框可视化。 |
| `onnx/` | YOLOv8n 模型转换与量化资源，包括 ONNX 模型、校准图片、生成校准 `.npy` 的脚本、量化后的 TFLite 和 DLA 模型，以及转换命令记录。 |

该 Demo 演示了 Linux 端部署 MTK APU/MDLA 模型的标准流程：

```text
ONNX / TFLite 模型
        │  mtk_onnx_converter / ncc-tflite（离线在 PC 上执行）
        ▼
      .dla 模型
        │  NeuronRuntimeV2_create / run（在 MTK 开发板上执行）
        ▼
  推理结果 -> 后处理 -> 可视化
```

### 1.1 运行环境与依赖

| 项目 | 说明 |
| --- | --- |
| 目标平台 | aarch64（ARM64）Linux，需为支持 MDLA/APU 且带 Neuron Runtime 的 MTK 平台 |
| 交叉编译工具链 | `aarch64-linux-gnu-gcc` / `aarch64-linux-gnu-g++` |
| 构建工具 | CMake >= 3.17、GNU Make |
| 编译选项 | C++17、`-fPIC -Wall -O2` |
| OpenCV | OpenCV 4.2（`3rdparty/opencv_420`，**头文件随仓库提供**；核心动态库 `libopencv_world.so` 约 103 MB，超过 GitHub 单文件 100 MB 限制，**需从 Release 下载**，见 [3.1](#31-前置条件)） |
| Neuron API | Neuron Runtime V2（`include/neuron/api/RuntimeV2.h`、`RuntimeAPI.h`、`Types.h`） |
| 运行期动态库 | 示例通过 `dlopen("libneuronusdk_runtime.mtk.so", RTLD_LAZY)` 加载，**仓库中未随附该库**，需由设备系统镜像或对应平台 SDK 提供 |
| 模型架构 | 转换命令中指定为 `mdla5.3`（部分命令同时启用 `edma3.6`） |

> 注意：不同版本的 Neuron SDK 运行库命名可能不同，例如部分 8.0 SDK 中为 `libneuron_runtime.so`。如果目标设备的运行库名称不同，需要修改 `yolov8/sample.cpp` 中 `dlopen()` 的库名，或在设备上建立指向实际运行库的软链接。

## 2. 目录结构

```text
Linux/
├── README.md                          # 本文档
├── yolov8/                            # YOLOv8n 目标检测示例
│   ├── CMakeLists.txt                 # aarch64 交叉编译及安装脚本
│   ├── sample.cpp                     # 示例主程序（前处理、Runtime 调用、后处理与可视化）
│   ├── bus.jpg                        # 测试图片（810x1080）
│   ├── model/
│   │   └── yolov8n_linux.dla         # 示例实际加载的 DLA 模型
│   ├── include/
│   │   └── neuron/api/                # Neuron Runtime V2 头文件
│   │       ├── RuntimeV2.h
│   │       ├── RuntimeAPI.h
│   │       └── Types.h
│   ├── 3rdparty/
│   │   └── opencv_420/
│   │       ├── include/               # OpenCV 头文件
│   │       └── lib/
│   │           ├── aarch64_Linux/     # 需从 Release 下载 libopencv_world.so（见 3.2）
│   │           └── aarch64_Android/   # 其它平台 OpenCV 库（本 Demo 未使用）
│   ├── .vscode/                       # VS Code 配置（调试时需按本机路径调整）
│   └── install/
│       └── yolov8/                    # 安装输出目录
│           ├── yolov8-sample          # 可执行文件
│           ├── yolov8n_linux.dla
│           ├── libopencv_world.so          # 需从 Release 下载（见 3.2）
│           └── bus.jpg
└── onnx/                              # 模型转换与量化资源
    ├── 转换命令.txt                    # 量化/非量化转换命令记录
    ├── img_npy.py                     # 从 image/ 生成量化校准 .npy
    ├── image/                         # 校准图片
    ├── img_npy/                       # 校准 npy 文件
    ├── yolov8n.onnx                   # ONNX 模型
    ├── yolov8n_q.tflite               # 量化后的 TFLite 模型
    └── yolov8n_q_linux.dla            # 量化后的 DLA 模型
```

## 3. 编译

### 3.1 前置条件

1. 已安装 `aarch64-linux-gnu-gcc`、`aarch64-linux-gnu-g++` 交叉工具链，并保证其在 `PATH` 中。
2. 已安装 CMake（>= 3.17）和 Make。
3. 若工具链路径/前缀不同，可按需修改 `yolov8/CMakeLists.txt` 中的：

   ```cmake
   set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
   set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
   ```

4. **获取 `libopencv_world.so`**（必做）。该库约 103 MB，超过 GitHub 单文件 100 MB 限制，因此**不随仓库提供**，需从 Release 下载后放到指定位置，详见 3.2。

### 3.2 获取 `libopencv_world.so`

仓库只包含 OpenCV **头文件**；`libopencv_world.so`（约 103 MB）因超过 GitHub 单文件 100 MB 限制，**未纳入 git**，改为随 Release 发布：

- Release 页面：<https://github.com/quectel-developer/QSM603FCP-EVK-DOCS/releases/tag/opencv-4.2.0-aarch64>
- 资产文件：`libopencv_world.so`（aarch64 Linux 版）

下载后放到以下两个位置（两份内容完全相同，`install/yolov8/` 那份是 `make install` 的输出副本）：

```bash
cd NPU/Linux/yolov8

# 1) 编译/链接用
cp /path/to/libopencv_world.so 3rdparty/opencv_420/lib/aarch64_Linux/

# 2) 直接使用仓库内预编译的 install/yolov8/yolov8-sample 时，运行期加载用
cp /path/to/libopencv_world.so install/yolov8/
```

```bash
# 校验架构，应显示 ELF 64-bit LSB shared object, ARM aarch64
file 3rdparty/opencv_420/lib/aarch64_Linux/libopencv_world.so
```

> 若只是重新编译验证，只需保留 `3rdparty/opencv_420/lib/aarch64_Linux/libopencv_world.so`，`CMakeLists.txt` 中的 `install(FILES ...)` 会自动把它一并安装到 `install/yolov8/`。
>
> `.gitignore` 已忽略 `libopencv_world.so`，避免误提交导致 push 再次被 GitHub 拒绝。

### 3.3 编译与安装

在 `Linux/yolov8` 目录下执行：

```bash
cd Linux/yolov8
mkdir -p build
cd build
cmake ..
make -j"$(nproc)"
make install
```

`CMakeLists.txt` 中的关键配置：

- `CMAKE_SYSTEM_NAME=Linux`、`CMAKE_SYSTEM_PROCESSOR=aarch64`
- 目标可执行文件名为 `yolov8-sample`
- 头文件目录：`include`、`3rdparty/opencv_420/include`
- 链接库目录：`3rdparty/opencv_420/lib/aarch64_Linux`
- 链接库：`dl`、`opencv_world`
- `CMAKE_INSTALL_PREFIX` 设置为 `../install`，安装目录名为 `yolov8`
- 安装文件：可执行文件、`model/yolov8n_linux.dla`、`libopencv_world.so`、`bus.jpg`

编译并安装后，产物位于 `Linux/yolov8/install/yolov8/`：

```text
install/yolov8/
├── bus.jpg
├── libopencv_world.so
├── yolov8-sample
└── yolov8n_linux.dla
```

> 说明：`build/CMakeCache.txt` 会缓存工具链和安装路径，修改 `CMakeLists.txt` 后建议删除 `build/` 重新执行 `cmake ..`。

## 4. 部署与运行

### 4.1 推送到开发板

可通过 `adb` 或 `scp`/`tar` 将 `install/yolov8` 整个目录拷贝至开发板，例如：

```bash
adb push Linux/yolov8/install/yolov8 /data/local/tmp/
```

> 注意：`libopencv_world.so` 不随仓库提供（见 3.2）。推送前请确认已把它放入 `install/yolov8/`，否则板子上运行会报 `error while loading shared libraries: libopencv_world.so`。

### 4.2 配置运行环境并执行

```bash
adb shell
cd /data/local/tmp/yolov8
chmod +x yolov8-sample

# 使 libopencv_world.so 可被加载
export LD_LIBRARY_PATH=$(pwd):$LD_LIBRARY_PATH

# 确保 libneuronusdk_runtime.mtk.so 所在目录也在 LD_LIBRARY_PATH 中
# 例如该库在 /vendor/lib64 或平台 SDK 的 lib 目录：
export LD_LIBRARY_PATH=/path/to/neuron/runtime/lib:$LD_LIBRARY_PATH

./yolov8-sample ./yolov8n_linux.dla ./bus.jpg
```

命令行参数：

| 参数 | 是否必选 | 说明 |
| --- | --- | --- |
| `argv[1]` | 是 | `.dla` 模型文件路径 |
| `argv[2]` | 是 | 输入图片路径（如 `./bus.jpg`） |

`argc` 必须等于 3，否则程序打印用法并退出。

### 4.3 运行输出

程序会依次输出以下信息：

- `The required size of the input buffer is 4915200`（640×640×3×4 字节，float32）
- 前处理耗时、推理耗时、后处理耗时（毫秒）
- `Saved boxed image: output_with_boxes.jpg (detections=N)`
- `Postprocess summary: output[0] max value = ..., index = ...`
- `Inference successfully!`

检测框可视化结果由 OpenCV `cv::imwrite` 直接编码为 JPEG 保存到**当前工作目录**下的 `output_with_boxes.jpg`（JPEG 质量 95），无需在 PC 上再做格式转换。每个检测框左上角会标注 COCO 类别名和置信度（格式如 `person 0.87`，绿色文字配黑色底）。

## 5. 源码解析（`yolov8/sample.cpp`）

### 5.1 主流程

1. **动态加载运行库**
   - 使用 `dlopen("libneuronusdk_runtime.mtk.so", RTLD_LAZY)` 打开 Neuron Runtime 动态库。
   - 通过 `dlsym` 获取以下函数指针：

     | 函数 | 作用 |
     | --- | --- |
     | `NeuronRuntimeV2_create` | 根据 `.dla` 文件创建 Runtime 实例 |
     | `NeuronRuntimeV2_getInputSize` | 查询输入 tensor 所需字节数 |
     | `NeuronRuntimeV2_getOutputNumber` | 查询输出 tensor 个数 |
     | `NeuronRuntimeV2_getOutputSize` | 查询指定输出 tensor 所需字节数 |
     | `NeuronRuntimeV2_run` | 执行同步推理 |
     | `NeuronRuntimeV2_release` | 释放 Runtime 实例 |

2. **创建 Runtime**

   ```cpp
   NeuronRuntimeV2_create(argv[1], 1, &runtime, 2048u);
   ```

   - 线程数为 `1`，backlog 为 `2048`。
   - 本示例未调用 `NeuronRuntimeV2_setQoSOption` 设置 QoS。

3. **查询输入大小并前处理**

   - 调用 `NeuronRuntimeV2_getInputSize(runtime, 0, &required_input_size)` 获取输入缓冲区大小，并据此分配 `input_buffer`。
   - 调用 `preprocess_image_to_chw_f32()` 对图片做预处理（见 5.2）。

4. **查询输出并分配缓冲区**

   - 先调用 `NeuronRuntimeV2_getOutputNumber()` 获取输出个数。
   - 遍历每个输出，调用 `NeuronRuntimeV2_getOutputSize()` 获取字节数，并为每个输出分配 `new unsigned char[...]`。
   - 将输入/输出封装为 `IOBuffer` 数组，传给 `SyncInferenceRequest`。

5. **执行同步推理**

   ```cpp
   SyncInferenceRequest req { inputs.data(), outputs.data() };
   NeuronRuntimeV2_run(runtime, req);
   ```

   并统计推理耗时。

6. **后处理、可视化与资源释放**

   - 解析 `outputs[0]` 进行 YOLOv8 解码、NMS、绘制检测框并通过 OpenCV 直接保存为 JPEG。
   - 打印 `outputs[0]` 的最大值与索引作为调试摘要。
   - 调用 `NeuronRuntimeV2_release()` 释放 Runtime，释放各输出缓冲区，最后 `dlclose()` 关闭动态库。

### 5.2 前处理逻辑

`preprocess_image_to_chw_f32()` 的处理步骤如下：

1. `cv::imread(image_path, cv::IMREAD_COLOR)` 读取为 BGR 图像；
2. `cv::cvtColor(..., COLOR_BGR2RGB)` 转为 RGB；
3. `cv::resize(..., cv::Size(640, 640))` **直接拉伸缩放**到 640×640（不做 letterbox 填充）；
4. `convertTo(CV_32FC3, 1.0f / 255.0f)` 归一化到 `[0, 1]` 的 float32；
5. `cv::split` 拆分通道，按通道连续拷贝成 **CHW** 布局；
6. 输出缓冲区大小为 `3 × 640 × 640 × sizeof(float) = 4,915,200` 字节。

> 模型输入约定：float32、RGB、CHW、NCHW 中的 `[1, 3, 640, 640]`，像素范围 `[0, 1]`。因此示例使用的模型应为支持 float32 输入的非量化模型 `yolov8n_linux.dla`。如果换成量化模型 `yolov8n_q_linux.dla`（通常为 uint8 输入），需要同步修改前处理的数据类型和归一化方式。

### 5.3 后处理逻辑

后处理位于 `main()` 中，硬编码了 YOLOv8 640×640 的输出约定：

- 只解析 `outputs[0]`，按 float32 读取。
- 认为输出形状为 `[84, N]`（84 = 4 个框坐标 + 80 个 COCO 类别，N = 8400 个 anchor）：
  - `x = out[0 * rows + i]`
  - `y = out[1 * rows + i]`
  - `w = out[2 * rows + i]`
  - `h = out[3 * rows + i]`
  - 类别分数位于 `out[(4 + c) * rows + i]`，`c = 0..79`
- 每个 anchor 取 80 类中最高分及其类别下标；分数低于 `0.25` 则过滤。
- 中心点格式 `(cx, cy, w, h)` 转为 `(x1, y1, x2, y2)`，并裁剪到 `[0, 639]`。
- 使用 **class-agnostic NMS**，IoU 阈值 `0.45`。
- 将保留下来的框以绿色矩形绘制到 640×640 的 RGB 输入缓冲区上；再通过 `draw_detection_labels()` 用 `cv::putText()` 在每个框左上角标注 `COCO 类别名 置信度`（如 `person 0.87`，黑底绿字，框顶部空间不足时绘制到框内顶部）。
- 最后转换为 BGR 并调用 `cv::imwrite()` 保存为 `output_with_boxes.jpg`（JPEG，质量 95），同时统计并打印 `outputs[0]` 中最大 float 值及其索引。

> 注意：
> - 可视化结果绘制在 640×640 的缩放图上，不回映射到原图；标签中的类别名来自代码内置的 80 类 COCO 名称表，置信度保留两位小数。
> - NMS 不区分类别；如需按类别 NMS，需要在 `nms()` 中增加 `class_id` 比较。
> - 除 `outputs[0]` 外，其余输出只分配了缓冲区，未参与后处理。

## 6. 模型转换与量化（`Linux/onnx`）

### 6.1 目录内容

| 文件/目录 | 说明 |
| --- | --- |
| `yolov8n.onnx` | YOLOv8n ONNX 模型，输入 `[1, 3, 640, 640]` |
| `image/` | 校准/测试图片（PNG） |
| `img_npy.py` | 生成量化校准 `.npy` 的脚本 |
| `img_npy/` | 已生成的校准数据，文件如 `0-01.png.npy`，形状 `[1, 3, 640, 640]`，float32 |
| `yolov8n_q.tflite` | 量化后的 TFLite 模型 |
| `yolov8n_q_linux.dla` | 量化后编译得到的 DLA 模型（约 3.4 MB） |
| `转换命令.txt` | 原始转换命令记录 |

### 6.2 转换工具依赖

- 在 PC（Linux x86_64）上执行转换，需要安装 MediaTek NeuroPilot SDK，并确保 `mtk_onnx_converter`、`ncc-tflite` 等在 `PATH` 中。
- 运行 `img_npy.py` 需要 Python 3 及 `numpy`、`Pillow`、`torch`、`torchvision`。
- 本工作区自带的 NeuroPilot SDK 位于 `neuropilot-sdk-basic-8.0.11-build20260211/`（版本信息见其 `NEUROPILOT_VERION`：NeuroPilot SDK 8.0.11，neuron 8.2.31，mtk_converter 8.16.0）。

### 6.3 生成校准数据

```bash
cd Linux/onnx
python3 img_npy.py
```

`img_npy.py` 的主要逻辑：

- 读取 `image/` 下最多 50 张图片；
- 使用 `torchvision.transforms.Resize(640)` + `CenterCrop(640)` + `ToTensor()`；
- 转为 RGB、float32、形状 `[1, 3, 640, 640]`；
- 保存到 `img_npy/`（`np.save` 会自动补全 `.npy` 后缀）。

> 校准脚本使用“短边缩放到 640 后中心裁剪”，而 `sample.cpp` 推理前处理是直接拉伸到 640×640，两者缩放/裁剪方式不同。如果对量化精度敏感，建议将校准脚本改为与推理前处理一致（直接 resize 到 640×640）。

### 6.4 量化模型转换命令

`转换命令.txt` 中的量化流程：

```bash
# 1) ONNX -> 量化 TFLite（使用 img_npy 作为校准数据）
mtk_onnx_converter \
  --input_model_file yolov8n.onnx \
  --output_file ./yolov8n_q.tflite \
  --quantize True \
  --calibration_data_dir ./img_npy \
  --input_value_ranges=0,1

# 2) TFLite -> DLA（仅 MDLA5.3）
ncc-tflite --arch=mdla5.3 yolov8n_q.tflite -o yolov8n_q_linux.dla --relax-fp32 --opt=3

# 或者同时启用 EDMA3.6
ncc-tflite --arch=mdla5.3,edma3.6 yolov8n_q.tflite -o yolov8n_q_linux.dla --relax-fp32 --opt=3
```

### 6.5 非量化模型转换命令

```bash
# 1) ONNX -> 非量化 TFLite
mtk_onnx_converter \
  --input_model_file yolov8n.onnx \
  --output_file yolov8n.tflite \
  --quantize False \
  --input_value_ranges=0,1

# 2) TFLite -> DLA
ncc-tflite --arch=mdla5.3,edma3.6 yolov8n.tflite -o yolov8n_linux.dla --relax-fp32 --opt=3
```

### 6.6 模型选择与替换

- 当前 `yolov8/model/yolov8n_linux.dla`（约 6.3 MB）对应非量化流程产物，输入为 float32，与 `sample.cpp` 当前前处理匹配。
- `onnx/yolov8n_q_linux.dla`（约 3.4 MB）对应量化流程产物；如需使用量化模型，需要确认并修改 `sample.cpp` 的输入类型（通常为 uint8）以及输出反量化处理。
- 替换模型时，将新的 `.dla` 放到 `yolov8/model/`，重新执行 `cmake`/`make install` 或运行时直接传入新模型路径即可。
- 转换生成的 `.dla` 必须与目标设备的 MDLA 架构匹配（本示例命令为 `mdla5.3`；以及可选的 `edma3.6`）。

## 7. 已知问题与注意事项

1. **Runtime 动态库不在仓库内**
   - 示例通过 `dlopen("libneuronusdk_runtime.mtk.so")` 加载，运行前需确保设备上存在该库且位于动态链接器搜索路径中。
   - 如果实际库名为 `libneuron_runtime.so`，需修改 `sample.cpp` 的 `dlopen()` 字符串或创建软链接。

2. **`printf` 格式串与参数不匹配**
   - `sample.cpp` 中前处理、后处理计时输出使用了如下格式：

     ```cpp
     printf("Preprocess time(avg %d runs): %.2f ms\n", preprocess_total_ms);
     printf("Postprocess time(avg %d runs): %.2f ms\n", postprocess_ms);
     ```

     格式串包含 `%d` 和 `%.2f` 两个占位符，但只传入了一个 `double` 参数，属于未定义行为，可能打印异常数值甚至崩溃。建议修正为例如：

     ```cpp
     printf("Preprocess time: %.2f ms\n", preprocess_total_ms);
     printf("Postprocess time: %.2f ms\n", postprocess_ms);
     ```

3. **输入尺寸和输出形状硬编码**
   - 前处理固定 640×640，后处理固定 84 列（4 + 80 类）和 80 个 COCO 类别，且假定只有 `outputs[0]` 承载检测结果。
   - 更换模型（如不同输入分辨率、不同类别数、多输出模型）时需要同步适配。

4. **量化/非量化模型与前处理必须匹配**
   - `sample.cpp` 使用 float32 输入（`0~1`），对应非量化模型 `yolov8n_linux.dla`。
   - 量化模型 `yolov8n_q_linux.dla` 通常期望 uint8 输入，直接混用会导致输入尺寸或数值错误（`preprocess_image_to_chw_f32` 会因 `tensor_size > dst_size` 报错）。

5. **输出格式为 JPG**
   - 输出文件 `output_with_boxes.jpg` 由 OpenCV 直接编码保存，位于运行时的当前工作目录，需要当前目录可写；设备上的 OpenCV 需包含 JPEG 编解码支持（本 Demo 已能读取 `bus.jpg`，通常已具备）。
   - 示例已不再生成 PPM 文件，无需额外执行 ImageMagick 转换。

6. **架构与运行环境**
   - 可执行文件为 aarch64 ELF，不能在 x86 主机直接运行；需在目标 ARM64 Linux 开发板上运行。
   - 建议运行前使用 `file yolov8-sample` 确认架构，使用 `ldd`（若目标板支持）或 `LD_DEBUG=libs` 排查依赖库加载问题。

7. **`libopencv_world.so` 不在仓库内**
   - 该库约 103 MB，超过 GitHub 单文件 100 MB 限制，push 会被 `GH001: Large files detected` 拒绝，因此已从 git 移除并改为 Release 提供，`.gitignore` 也已忽略该文件名。
   - 克隆仓库后需按 3.2 手动下载并放置，否则编译阶段会因缺少链接库失败，运行阶段会因 `dlopen` 失败报 `error while loading shared libraries`。

## 8. 常见问题排查

| 现象 | 可能原因 | 处理方式 |
| --- | --- | --- |
| `error while loading shared libraries: libopencv_world.so` | ① 未把当前目录加入 `LD_LIBRARY_PATH`；② `install/yolov8/` 里根本没有该文件 | ① `export LD_LIBRARY_PATH=$(pwd):$LD_LIBRARY_PATH`；② 按 3.2 从 Release 下载后放入该目录，再重新推送 |
| `Failed to open libneuronusdk_runtime.mtk.so` | 运行库不存在或不在搜索路径 | 从设备镜像/平台 SDK 获取运行库，加入 `LD_LIBRARY_PATH`，或修改 `dlopen` 中的库名 |
| `Find NeuronRuntimeV2_xxx function failed` | 加载到了不兼容版本的 Runtime 库 | 确认使用支持 Runtime V2 API 的 Neuron Runtime 版本 |
| `Failed to create Neuron runtime` | 模型与平台 MDLA 架构不匹配、驱动/固件缺失或模型文件损坏 | 检查转换时的 `--arch`（如 `mdla5.3`）、设备 APU 驱动状态和模型文件 |
| `Input tensor bytes(...) is larger than runtime required size(...)` | 模型输入不是 `[1,3,640,640]` float32，或误用了量化模型 | 换成匹配的模型，或修改前处理分辨率/数据类型 |
| `Failed to preprocess image` / `Cannot open image` | 图片路径错误、无读取权限或图片损坏 | 检查图片路径和权限 |
| 无 `output_with_boxes.jpg` 输出 | `outputs[0]` 大小不是 84 的整数倍、检测数为 0、当前目录不可写或 OpenCV 缺少 JPEG 编码支持 | 查看程序日志，确认模型输出形状和目录写权限 |
| `Exec format error` | 推送了非 aarch64 可执行文件 | 使用 `file` 检查，并使用 aarch64 工具链重新编译 |

## 9. 参考

- Neuron Runtime V2 API 头文件：`yolov8/include/neuron/api/RuntimeV2.h`
- Neuron Runtime 数据类型与错误码：`yolov8/include/neuron/api/Types.h`
- 模型转换命令原文：`onnx/转换命令.txt`
- 校准数据生成脚本：`onnx/img_npy.py`
