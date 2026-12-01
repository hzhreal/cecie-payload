#   Copyright (C) 2025 John Törnblom
#
# This file is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; see the file COPYING. If not see
# <http://www.gnu.org/licenses/>.

# Taken from samples and modified

HOST ?= PS
PORT ?= 9021

ifdef PS5
	ifdef PS5_PAYLOAD_SDK
		include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
	else
		$(error PS5_PAYLOAD_SDK is undefined)
	endif
	HOST := $(PS5_HOST)
	PORT := $(PS5_PORT)
	DEPLOY := $(PS5_DEPLOY)
	OBJ_DIR := ps5obj
	PAYLOAD := ps5cecie.elf
else
	ifdef PS4_PAYLOAD_SDK
		include $(PS4_PAYLOAD_SDK)/toolchain/orbis.mk
	else
		$(error PS4_PAYLOAD_SDK is undefined)
	endif
	HOST := $(PS4_HOST)
	PORT := $(PS4_PORT)
	DEPLOY := $(PS4_DEPLOY)
	OBJ_DIR := ps4obj
	PAYLOAD := ps4cecie.elf
endif

SRC_DIR := source
INC_DIR := include

SRCS := $(wildcard $(SRC_DIR)/*.c)
HDRS := $(wildcard $(INC_DIR)/*.h)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

CFLAGS := -Wall -Werror -g
ifdef PS5
	CFLAGS += -DPS5
endif
LIBS := -lSceFsInternalForVsh

all: $(PAYLOAD)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HDRS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

%.elf: $(OBJS)
	$(CC) $(CFLAGS) $(LIBS) $^ -o $@

clean:
	-rm -rf ps4obj ps5obj *.elf

test: $(PAYLOAD)
	$(DEPLOY) -i -h $(HOST) -p $(PORT) $^

.PHONY: all clean test

