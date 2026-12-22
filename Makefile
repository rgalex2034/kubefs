BUILD_NAME = kubefs
OUT ?= build

BASE_FLAGS = -Wall -Wextra -Wpedantic -Wshadow
LIBS = -lfuse3 -lkubernetes -lcurl -lcrypto -lyaml -ljson-c

.PHONY: clean clean-build clean-debug build debug rebuild

build:
	mkdir -p $(OUT)
	gcc $(CFLAGS) $(BASE_FLAGS) -o $(OUT)/$(BUILD_NAME) src/*.c $(LIBS)

clean:
	rm -rdf $(OUT)

rebuild: clean build
