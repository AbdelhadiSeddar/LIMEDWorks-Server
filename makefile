PROJECT = LIMEDWorks-Server
ACRONYM := LWAS
LOW_ACRONYM:= lwas
CC := c11
COMPILER := clang --std=$(CC)

C_FLAGS := -gdwarf-4 -l:libsnf.so.0.0-alpha -luuid -lpq -O3 -lm
C_INCLUDE_DIR :=  -I$(shell pg_config --includedir)
CURRENT_PATH = $(shell pwd)/

OUT_PATH := $(CURRENT_PATH)bin/
SRC_PATH := $(CURRENT_PATH)src/
LIB_PATH := $(CURRENT_PATH)src/lib/
GEN_PATH := $(CURRENT_PATH)src/gen/
TST_PATH := $(CURRENT_PATH)tests/

C_FILES := $(wildcard $(SRC_PATH)*.c)
C_DB_FILES := $(wildcard $(SRC_PATH)db/*.c)
C_LIB_FILES := $(wildcard $(LIB_PATH)*.c)
C_GEN_FILES := $(wildcard $(GEN_PATH)*.c)
C_METHODS_FILES := $(wildcard $(SRC_PATH)methods/*.c)


GLOBAL_BIN_PATH := /usr/bin/
GLOBAL_TMP_PATH := /var/tmp/


all: build

check_buildpath:
ifeq (,$(wildcard $(OUT_PATH)))
	mkdir $(OUT_PATH)
endif

build: check_buildpath 
	$(COMPILER) main.c $(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_GEN_FILES) $(C_METHODS_FILES)  -o $(OUT_PATH)$(ACRONYM) $(C_FLAGS) $(C_INCLUDE_DIR) 

buildsan: check_buildpath
	$(COMPILER) main.c $(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_GEN_FILES) $(C_METHODS_FILES) -fsanitize=address -static-libsan -o $(OUT_PATH)$(ACRONYM) $(C_FLAGS) $(C_INCLUDE_DIR)

run: build
	$(OUT_PATH)$(ACRONYM)

san: buildsan
	ASAN_OPTIONS="log_path=bin/asan.log" $(OUT_PATH)$(ACRONYM) --debug
	chmod -R 755 bin/ 
val: build
	valgrind --leak-check=full \
         --show-leak-kinds=all \
         --track-origins=yes \
         --verbose \
         --log-file=valgrind-out.txt \
         $(OUT_PATH)$(ACRONYM) -d
gdb: build
	gdb $(OUT_PATH)$(ACRONYM)

clean:
	rm $(OUT_PATH)*
	rm $(TST_PATH)*.out

t_%:
	$(COMPILER) $(TST_PATH)$(patsubst t_%,%, $@).c \
	$(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_GEN_FILES) $(C_METHODS_FILES) \
	$(C_FLAGS) $(C_INCLUDE_DIR) \
	-o $(TST_PATH)$@.out
	$(TST_PATH)$@.out
sant_%:
	$(COMPILER) $(TST_PATH)$(patsubst sant_%,%, $@).c \
	$(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_GEN_FILES) $(C_METHODS_FILES) \
	$(C_FLAGS) $(C_INCLUDE_DIR) \
	-fsanitize=address -static-libsan -o $(TST_PATH)$@.out
	$(TST_PATH)$@.out
gdbt_%:
	$(COMPILER) $(TST_PATH)$(patsubst gdbt_%,%, $@).c \
	$(C_FILES) $(C_DB_FILES) $(C_LIB_FILES) $(C_GEN_FILES) $(C_METHODS_FILES) \
	$(C_FLAGS) $(C_INCLUDE_DIR) \
	-o $(TST_PATH)$@.out
	gdb $(TST_PATH)$@.out

gen_canvas_pdf:
	wkhtmltopdf --enable-local-file-access file://$(GEN_PATH)gen_canva_html_example.html $(OUT_PATH)gen_canva_html_example.pdf

install:
	echo "Note: Execute this in SUDO or ROOT, also make sure You have SNF(= 0.0.3-alpha) and libpq-dev Installed";	
	echo "Building LIMEDWorks API Server"
	make build
	echo "Preparing binary"
	if [ -f " $(GLOBAL_BIN_PATH)$(ACRONYM) " ]; then rm $(GLOBAL_BIN_PATH)$(ACRONYM); fi;
	if [ -f "$(GLOBAL_BIN_PATH)$(LOW_ACRONYM)" ]; then rm $(GLOBAL_BIN_PATH)$(LOW_ACRONYM); fi;
	if [ -f " $(GLOBAL_TMP_PATH)$(ACRONYM) " ]; then rm $(GLOBAL_TMP_PATH)$(ACRONYM); fi;
	mv $(OUT_PATH)$(ACRONYM) $(GLOBAL_BIN_PATH)$(ACRONYM)
	ln -s $(GLOBAL_BIN_PATH)$(ACRONYM) $(GLOBAL_BIN_PATH)$(LOW_ACRONYM)
	echo "Preparing folders"
	if [ ! -f "$(GLOBAL_BIN_PATH)$(LOW_ACRONYM)" ]; then rm -rf mkdir $(GLOBAL_TMP_PATH)$(ACRONYM); fi;
	echo "Preparing Service ($(ACRONYM))"
	bash service_install.sh
	echo "Done! To start you can run service $(ACRONYM) start. executable command: $(ACRONYM) or $(LOW_ACRONYM)"
