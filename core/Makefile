CC     := clang
CFLAGS := -std=c17 -Wall -Wextra -Wpedantic -Werror -Isrc -Iinclude \
          -isystem vendor/uuidv7 -isystem vendor/sqlite -Ibuild/gen
DEBUG  := -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer
LDLIBS :=

SQLITE_FLAGS := -DSQLITE_DQS=0 \
                -DSQLITE_THREADSAFE=1 \
                -DSQLITE_DEFAULT_MEMSTATUS=0 \
                -DSQLITE_DEFAULT_WAL_SYNCHRONOUS=1 \
                -DSQLITE_OMIT_DEPRECATED

SRC        := $(wildcard src/*.c src/*/*.c)
OBJ        := $(SRC:src/%.c=build/%.o) build/sqlite3.o
TEST_SRC   := $(wildcard tests/*.c)
MIGRATIONS := $(wildcard migrations/*.sql)
GEN        := $(MIGRATIONS:migrations/%.sql=build/gen/%.sql.h)

FORMAT_SRC := $(wildcard src/*.c src/*.h src/*/*.c src/*/*.h include/*.h tests/*.c tests/*.h)

.DEFAULT_GOAL := test

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEBUG) -MMD -c $< -o $@

build/sqlite3.o: vendor/sqlite/sqlite3.c
	@mkdir -p $(dir $@)
	$(CC) -O2 -w $(SQLITE_FLAGS) -c $< -o $@

build/gen/%.sql.h: migrations/%.sql
	@mkdir -p $(dir $@)
	{ echo 'static const char migration_$*[] = {'; xxd -i < $<; echo ', 0x00 };'; } > $@

build/db.o: $(GEN)

build/test: $(OBJ) $(TEST_SRC)
	$(CC) $(CFLAGS) $(DEBUG) $^ $(LDLIBS) -o $@

test: build/test
	./build/test

gen: $(GEN)

clean:
	rm -rf build

format:
	clang-format -i $(FORMAT_SRC)
	for f in $(MIGRATIONS); do sql-formatter --language sqlite --fix "$$f"; done

-include $(OBJ:.o=.d)
.PHONY: test gen clean format
