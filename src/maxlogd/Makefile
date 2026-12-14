CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra
maxlogd: maxlogd.c
	$(CC) $(CFLAGS) -o $@ $< -lsqlite3 -lcrypto
clean:
	rm -f maxlogd
