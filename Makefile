CC = gcc
CFLAGS = -I./include -I/usr/include/rockchip -fPIC -Wall -O2
LDFLAGS = -shared
LIBS = -lrockchip_mpp -lrga

SRC_DIR = src
OBJ_DIR = obj
LIB_DIR = lib

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))
TARGET = $(LIB_DIR)/librk_hw_base.so

all: $(TARGET)

$(TARGET): $(OBJS)
	mkdir -p $(LIB_DIR)
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(LIB_DIR)

.PHONY: all clean
