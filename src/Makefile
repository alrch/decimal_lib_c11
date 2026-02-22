CC = @gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -I./include -I./lib
LIB_SRC = ./lib/*.c
SRC_TEST = ./tests/*.c
UNAME_S = $(shell uname -s)

ifndef VERBOSE
	MAKEFLAGS += --no-print-directory
endif

ifeq ($(UNAME_S),Linux)
	CC += -DLINUX
	FLAGS_TEST = -lcheck -lsubunit -lm
	CMD_OPEN = xdg-open
else ifeq ($(UNAME_S),Darwin)
	CC += -DDARWIN
	FLAGS_TEST = -lcheck
	CMD_OPEN = open
endif

.PHONY: all test s_decimal.a gcov_report cpp clean open clangtest clang

all: s_decimal.a test gcov_report

test: s_decimal.a
	@rm -f ./test
	$(CC) $(CFLAGS) $(SRC_TEST) ./s_decimal.a $(FLAGS_TEST) -o ./test
	./test

s_decimal.a:
	@rm -f ./s_decimal.a
	$(CC) $(CFLAGS) -c $(LIB_SRC)
	@ar rc ./s_decimal.a *.o
	@ranlib ./s_decimal.a
	@rm -f *.o

gcov_report:
	@rm -rf ./gcov_report ./report
	$(CC) $(CFLAGS) -c $(LIB_SRC) --coverage
	@ar rc ./libs_decimal.a *.o
	@ranlib ./libs_decimal.a
	@rm -f *.o
	$(CC) $(CFLAGS) $(SRC_TEST) -L. -ls_decimal --coverage $(FLAGS_TEST) -o ./gcov_report
	-@./gcov_report > /dev/null 2>&1
	@mkdir -p report
	@lcov -q -t "gcov_report" -o gcov_report.info -c -d .
	@genhtml -q gcov_report.info -o report
	@rm -f *.gcno *.gcda *.gcov gcov_report.info ./libs_decimal.a

cpp:
	cppcheck --enable=all --suppress=missingIncludeSystem ./lib/*.c ./tests/*.c

clean:
	@rm -rf \
		./test ./gcov_report ./report \
		./s_decimal.a ./libs_decimal.a \
		*.o *.gcno *.gcda *.gcov *.info

open:
	$(CMD_OPEN) "./report/index.html"

clangtest:
	@clang-format --style=Google -n ./include/*.h ./lib/*.c ./lib/*.h ./tests/*.c

clang:
	@clang-format --style=Google -i ./include/*.h ./lib/*.c ./lib/*.h ./tests/*.c