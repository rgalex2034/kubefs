DEBUG_DIR = debug
BUILD_NAME = kubefs
OUT ?= build

.PHONY: clean clean-build clean-debug build debug rebuild

build:
	mkdir -p $(OUT)
	gcc -Wall -Wextra -Wpedantic -Wshadow -o $(OUT)/$(BUILD_NAME) src/*.c -lfuse3 -lkubernetes -lcurl -lcrypto -lyaml -ljson-c

clean-build:
	rm -rdf $(OUT)

debug:
	mkdir -p $(DEBUG_DIR)
	gcc -g -o $(DEBUG_DIR)/$(BUILD_NAME) src/*.c -lfuse3 -lkubernetes -lcurl -lcrypto -lyaml -ljson-c

clean-debug:
	rm -rdf $(DEBUG_DIR)

clean: clean-build clean-debug

rebuild: clean-build build
