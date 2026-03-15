CC=gcc
SRCS=src/utils/string/string.c src/config/config.c main.c
OBJS=${SRCS.c=.o}
CFLAGS=-std=c99 -Werror -Wall -Wextra -Wvla -pedantic -fsanitize=address

httpd: ${OBJS}
	${MAKE} -C src
	mv src/httpd .

env:
	python3 -m venv tests/env
	tests/env/bin/pip install -r tests/requirements.txt

check: httpd env
	touch tests/file_test/Unaccessible
	chmod 000 tests/file_test/Unaccessible
	touch out.log
	cp httpd tests
	tests/env/bin/pytest -v tests/*.py

clean:
	${MAKE} -C src $@
	${RM} httpd tests/httpd out.log tests/out.log tests/file_test/Unaccessible

.PHONY: clean
