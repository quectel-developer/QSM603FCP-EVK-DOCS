# ==== 板端编译工具链自举（仅 aarch64 板上生效，开发机 x86 不触发）====
# 首次 make 时自动解压模块仓 tools/ 下的工具链到 /opt/gcc 并注入 PATH；
# 以 stamp 标记安装完成，旧安装无 stamp 会自动覆盖重装修复
UNAME_M := $(shell uname -m)
TC_DIR   := /opt/gcc
TC_STAMP := $(TC_DIR)/.qth-tc-installed
ifeq ($(UNAME_M),aarch64)
ifeq ($(wildcard $(TC_STAMP)),)
TC_TAR := $(dir $(lastword $(MAKEFILE_LIST)))tools/qth-toolchain-aarch64.tar.gz
$(info INFO: installing toolchain -> $(TC_DIR) ...)
TC_INSTALL := $(shell mkdir -p $(TC_DIR) && tar xzf "$(TC_TAR)" -C $(TC_DIR) 2>&1 && touch $(TC_STAMP) && echo OK)
ifneq ($(TC_INSTALL),OK)
$(error toolchain install failed: $(TC_INSTALL))
endif
$(info INFO: toolchain installed.)
endif
export PATH := $(TC_DIR)/usr/local/bin:$(TC_DIR)/usr/bin:$(PATH)
export LD_LIBRARY_PATH := $(TC_DIR)/usr/lib/aarch64-linux-gnu:$(TC_DIR)/usr/lib:$(if $(LD_LIBRARY_PATH),$(LD_LIBRARY_PATH))
endif

include makefile.mk

TARGET_NAME := $(OBJS_DIR)/qth_linux
SOURCE_FILES_AT += $(SOURCE_FILES)
SOURCE_FILES_OC += $(SOURCE_FILES)

O_FILES_AT = ${addprefix $(OBJS_DIR)/,$(SOURCE_FILES_AT:.c=.o)}
O_FILES_OC = ${addprefix $(OBJS_DIR)/,$(SOURCE_FILES_OC:.c=.o)}
INC_DIR = ${addprefix -I ,$(HEADER_DIRS)}


.PHONY: AT
AT: $(O_FILES_AT)
	$(CC) $^ -o $(TARGET_NAME).bin  $(LDFLAGS)

.PHONY: OPEN
OPEN: $(O_FILES_OC)
	$(CC) $^ -o $(TARGET_NAME).bin  $(LDFLAGS)

# 最小上云 Demo（WiFi + BLE / 4G 二合一，运行时用命令行参数选择模式）：
#   make DEMO                               -> .output/qth_demo.bin（同时更新 qth_linux.bin）
#   ./.output/qth_demo.bin --wifi           -> WiFi + BLE 配网上云
#   ./.output/qth_demo.bin --4g             -> 4G（系统先拨号 4G，SDK 核心直连）上云
#   可选宏：[EXTRA_CFLAGS='-DDEMO_PK=\"...\" -DDEMO_PS=\"...\" -DDEMO_WIFI_SSID=\"...\" -DDEMO_WIFI_PWD=\"...\"']
.PHONY: DEMO
DEMO:
	rm -f $(OBJS_DIR)/qth_app/Qth_cloudDemo.o
	$(MAKE) OPEN QTH_APP_MAIN=qth_app/Qth_cloudDemo.c
	cp -f $(TARGET_NAME).bin $(OBJS_DIR)/qth_demo.bin

.PHONY: clean
clean:
	rm -rf $(OBJS_DIR)

$(OBJS_DIR)/%.o : %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INC_DIR) -c $< -o $@