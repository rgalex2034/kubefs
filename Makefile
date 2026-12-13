BUILD_DIR = build
BUILD_NAME = kubefs
OUT ?= $(BUILD_DIR)/$(BUILD_NAME)

build:
	mkdir -p $(BUILD_DIR)
	gcc -o $(OUT) src/*.c -lfuse3 -lkubernetes -lcurl -lcrypto -lyaml

clean:
	rm -rdf $(BUILD_DIR)

rebuild: clean build

run: build
	$(OUT) -f
