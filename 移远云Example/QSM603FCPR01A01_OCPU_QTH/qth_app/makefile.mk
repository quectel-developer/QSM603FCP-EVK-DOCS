# 应用主程序源文件（均实现 qthsdk_main，一次选一个）：
#   qth_app/Ql_iotMain.c    完整 demo（默认）
#   qth_app/Qth_cloudDemo.c 最小上云 demo（make DEMO；运行时用 --wifi / --4g 选择联网方式）
#   qth_app/Qth_minCloud.c  旧版单文件最小上云示例（保留）
# 也可手动指定：make OPEN QTH_APP_MAIN=qth_app/Qth_cloudDemo.c
QTH_APP_MAIN ?= qth_app/Ql_iotMain.c
SOURCE_FILES += $(QTH_APP_MAIN)
