# Jarvis modular build (Termux)
#   make
#   make clean

PIPER ?= $(HOME)/piper-tts/piper1-gpl/libpiper
CC    ?= cc
CFLAGS  = -O3 -pipe -Wall -I. -I$(PIPER)/install/include
LDFLAGS = -L$(PIPER)/install/lib -lpiper -Wl,-rpath,$(PIPER)/install/lib

SRCS = main.c tts.c wake.c stt.c llm.c bridge.c commands.c phone.c
OBJS = $(SRCS:.c=.o)
BIN  = jarvis3

.PHONY: all clean run

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c jarvis.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(BIN)

run: $(BIN)
	./$(BIN)
