#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include "qhal_sdk_config.h"
#if 1 == CONFIG_PLATFORM_ENABLE_BLE && 1 == CONFIG_CLOUD_ENABLE_BLE
#include "qth_ble.h"

static volatile sig_atomic_t g_termination_signal = 0;

static void handle_termination_signal(int signal_number)
{
    g_termination_signal = signal_number;
}
#endif

extern void qthsdk_main(void);
int qth_mainArgc = 0;
char **qth_mainArgv = 0;
int main(int argc, char **argv)
{
    qth_mainArgc = argc;
    qth_mainArgv = argv;
    signal(SIGPIPE, SIG_IGN);
#if 1 == CONFIG_PLATFORM_ENABLE_BLE && 1 == CONFIG_CLOUD_ENABLE_BLE
    signal(SIGINT, handle_termination_signal);
#endif
    qthsdk_main();
#if 1 == CONFIG_PLATFORM_ENABLE_BLE && 1 == CONFIG_CLOUD_ENABLE_BLE
    while (!g_termination_signal)
    {
        sleep(1);
    }
    Qth_bleDeinit();
    return 128 + g_termination_signal;
#else
    while (1)
    {
        sleep(100);
    }
#endif
}
