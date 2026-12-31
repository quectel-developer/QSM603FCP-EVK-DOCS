SOURCE_FILES_AT += main_at.c $(wildcard mbedtls/mbedtls/*.c)
SOURCE_FILES_OC += main_oc.c $(wildcard mbedtls/mbedtls/*.c)
HEADER_DIRS += . mbedtls
OBJS_DIR = .output

CFLAGS += -ggdb -rdynamic -O0 -fPIC -Werror=unused-parameter -Werror=implicit-function-declaration
CFLAGS +=-std=gnu89 -Werror -Wextra -Wshadow -Wpointer-arith -Wunreachable-code -Wcast-align -Wno-unused-function -Wredundant-decls
CFLAGS += -ffunction-sections -fdata-sections -fstack-protector-all
CFLAGS += $(EXTRA_CFLAGS)

LDFLAGS += -Werror -lm -L/usr/lib/ -lpthread -Wl,--gc-sections -Wl,-Map,$(TARGET_NAME).map
-include qthsdk/makefile.mk
-include qth_app/makefile.mk
