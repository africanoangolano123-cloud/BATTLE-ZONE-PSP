# ARENA PSP - compilacao da versao enviada (Fase 4C)
TARGET = ArenaPSP
OBJS = src/main.o

INCDIR = include
CFLAGS = -O2 -G0 -Wall -std=gnu99 -fno-math-errno
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Arena PSP - Gladiador

LIBS = -lpspgum -lpspgu -lpspnet_adhocmatching -lpspnet_adhocctl -lpspnet_adhoc -lpspnet -lpspwlan -lpsputility -lm

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
