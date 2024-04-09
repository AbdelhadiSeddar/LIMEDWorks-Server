PROJECT = LIMEDWorks-Server

CC := c11
COMPILER := clang --std=$(CC)

C_FLAGS := -g -lsnf -lm -luuid -lpthread -lpq
C_INCLUDE_DIR :=  -I$(shell pg_config --includedir)
CURRENT_PATH = $(shell pwd)/

OUT_PATH := $(CURRENT_PATH)bin/
LIB_PATH := $(CURRENT_PATH)src/lib/
SRC_PATH := $(CURRENT_PATH)src/
TST_PATH := $(CURRENT_PATH)tests/

C_FILES := $(wildcard $(SRC_PATH)*.c)
C_DB_FILES := $(wildcard $(SRC_PATH)db/*.c)
C_LIB_FILES := $(wildcard $(LIB_PATH)*.c)
.SILENT:

all: build

build: 
	$(COMPILER) main.c $(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) -o $(OUT_PATH)$(PROJECT) $(C_FLAGS) $(C_INCLUDE_DIR) 

run: build
	$(OUT_PATH)$(PROJECT)

gdb: build
	gdb $(OUT_PATH)$(PROJECT)

clean:
	rm $(OUT_PATH)*

install: 

t_%:
	$(COMPILER) $(TST_PATH)$(patsubst t_%,%, $@).c \
	$(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) \
	$(C_FLAGS) $(C_INCLUDE_DIR) \
	-o $(TST_PATH)$@.out
	$(TST_PATH)$@.out
gdbt_%:
	$(COMPILER) $(TST_PATH)$(patsubst gdbt_%,%, $@).c \
	$(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) \
	$(C_FLAGS) $(C_INCLUDE_DIR) \
	-o $(TST_PATH)$@.out
	gdb $(TST_PATH)$@.out
