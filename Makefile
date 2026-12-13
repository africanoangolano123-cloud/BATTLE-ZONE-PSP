TARGET = BATTLE-ZONE
OBJS = src/main.o src/arena.o src/model.o

INCDIR = include
CFLAGS = -O2 -G0 -Wall -Wextra
CXXFLAGS = $(CFLAGS)
ASFLAGS = $(CFLAGS)

BUILD_PRX = 1
PSP_FW_VERSION = 660
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = BATTLE ZONE - MODO GLADIADOR

LIBS = -lpspgum -lpspgu -lm

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
