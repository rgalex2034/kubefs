DEBUG_DIR = debug
BUILD_DIR = build
BUILD_NAME = kubefs
OUT ?= $(BUILD_DIR)/$(BUILD_NAME)

build:
	mkdir -p $(BUILD_DIR)
	gcc -o $(OUT) src/*.c -lfuse3 -lkubernetes -lcurl -lcrypto -lyaml -ljson-c

clean-build:
	rm -rdf $(BUILD_DIR)

debug:
	mkdir -p $(DEBUG_DIR)
	gcc -g -o $(DEBUG_DIR)/$(BUILD_NAME) src/*.c -lfuse3 -lkubernetes -lcurl -lcrypto -lyaml -ljson-c

clean-debug:
	rm -rdf $(DEBUG_DIR)

clean: clean-build clean-debug

rebuild: clean-build build

run: build
	$(OUT) -f
