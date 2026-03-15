CC=gcc
SRCS=utils/string/string.c logger/logger.c config/config.c http/http.c http/respond.c server/server.c daemon/daemon.c main.c
OBJS=${SRCS:.c=.o}
CFLAGS=-std=c99 -Wall -Werror -Wextra -Wvla -pedantic 
CFLAGS_DEBUG=-g -fsanitize=address
LOG_FILE=--log_file Log_file
DAEMON=--daemon restart

MANUEL=./httpd ./config --pid_file pid_file --server_name name --port 8080 --ip 127.0.0.1 --root_dir ../tests/file_test ${DAEMON} #${LOG_FILE}

all: ${OBJS}
	${CC} ${OBJS} -o httpd -fsanitize=address

manuel: all
	${MANUEL}

debugdb: CFLAGS += ${CFLAGS_DEBUG}
debugdb: clean all
	gdb --args ${MANUEL}

debugnodb: CFLAGS += ${CFLAGS_DEBUG}
debugnodb: clean all
	${MANUEL} 2&>1

clean:
	${RM} ${OBJS} httpd HTTPd.log

.PHONY: clean
