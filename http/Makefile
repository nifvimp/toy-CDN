MODULES := hddcache/hddcachemodule.c
TEST_SRCS=$(wildcard tests/*.c)
TESTS=$(patsubst %.c,%,$(TEST_SRCS))
SRCS=$(filter-out $(MODULES) $(TEST_SRCS),$(wildcard *.c) $(wildcard **/*.c))
OBJS=$(patsubst %.c,%.o,$(SRCS))

CFLAGS=-g -std=gnu11
CC=gcc

ifeq ($(shell uname), Darwin)
	LEAKTEST ?= leaks --atExit --
else
	LEAKTEST ?= valgrind --leak-check=full
endif

.PHONY: all clean test valgrind setup

all: setup

$(TESTS): %: %.o $(OBJS)
	$(CC) $(CFLAGS) -DTEST -o $@ $^

test: $(TESTS)
	$(foreach test,$(TESTS), ./${test};)


valgrind:  $(TESTS)
	$(foreach test,$(TESTS),$(LEAKTEST) ./${test};)

clean:
	rm -rf $(OBJS) $(TESTS) $(addsuffix .o,$(TESTS)) hddcache/*.so *.img
	rm -rf build cached-content

setup:
	@if [ $$(python3 setup.py build_ext --inplace>&2; echo $$?) -eq 0 ]; then \
		:; \
	else \
		python setup.py build_ext --inplace; \
	fi

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<
