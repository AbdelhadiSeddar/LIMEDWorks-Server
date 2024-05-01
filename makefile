PROJECT = LIMEDWorks-Server
ACRONYM := LWAS
LOW_ACRONYM:= lwas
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
C_METHODS_FILES := $(wildcard $(SRC_PATH)methods/*.c)
.SILENT:

GLOBAL_BIN_PATH := /usr/bin/
GLOBAL_TMP_PATH := /var/tmp/


all: build

check_buildpath:
ifeq (,$(wildcard $(OUT_PATH)))
	mkdir $(OUT_PATH)
endif

build: check_buildpath 
	$(COMPILER) main.c $(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_METHODS_FILES)  -o $(OUT_PATH)$(ACRONYM) $(C_FLAGS) $(C_INCLUDE_DIR) 

buildsan: check_buildpath
	$(COMPILER) main.c $(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_METHODS_FILES) -fsanitize=address -static-libsan -o $(OUT_PATH)$(ACRONYM) $(C_FLAGS) $(C_INCLUDE_DIR)

run: build
	$(OUT_PATH)$(ACRONYM) --debug

san: buildsan
	$(OUT_PATH)$(ACRONYM)

gdb: build
	gdb $(OUT_PATH)$(ACRONYM)

clean:
	rm $(OUT_PATH)*
	rm $(TST_PATH)*.out

t_%:
	$(COMPILER) $(TST_PATH)$(patsubst t_%,%, $@).c \
	$(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_METHODS_FILES) \
	$(C_FLAGS) $(C_INCLUDE_DIR) \
	-o $(TST_PATH)$@.out
	$(TST_PATH)$@.out
gdbt_%:
	$(COMPILER) $(TST_PATH)$(patsubst gdbt_%,%, $@).c \
	$(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_METHODS_FILES) \
	$(C_FLAGS) $(C_INCLUDE_DIR) \
	-o $(TST_PATH)$@.out
	gdb $(TST_PATH)$@.out

install:
	echo "Note: Execute this in SUDO or ROOT, also make sure You have SNF(>= 0.0.1-alpha) and libpq Installed";	
	echo "Building LIMEDWorks API Server"
	make build
	echo "Preparing binary"
	if [ -f " $(GLOBAL_BIN_PATH)$(ACRONYM) " ]; then rm $(GLOBAL_BIN_PATH)$(ACRONYM); fi;
	if [ -f "$(GLOBAL_BIN_PATH)$(LOW_ACRONYM)" ]; then rm $(GLOBAL_BIN_PATH)$(LOW_ACRONYM); fi;
	mv $(OUT_PATH)$(ACRONYM) $(GLOBAL_BIN_PATH)$(ACRONYM)
	ln -s $(GLOBAL_BIN_PATH)$(ACRONYM) $(GLOBAL_BIN_PATH)$(LOW_ACRONYM)
	echo "Preparing folders"
	if [ ! -f "$(GLOBAL_BIN_PATH)$(LOW_ACRONYM)" ]; then rm -rf mkdir $(GLOBAL_TMP_PATH)$(ACRONYM); fi;
	echo "Preparing Service ($(ACRONYM))"
	bash service_install.sh
	echo "Done! To start you can run service $(ACRONYM) start. executable command: $(ACRONYM) or $(LOW_ACRONYM)"
