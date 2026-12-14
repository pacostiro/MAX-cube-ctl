# define the C compiler to use
CC = gcc
# define any compile-time flags
CFLAGS = -Wall -g

INCLUDES += -I./src/maxproto

PARSEY = src/maxctl/parse.y
PARSER = src/maxctl/parse.c
SRCS = src/maxproto/max.c src/maxproto/base64.c src/maxproto/maxmsg.c
SRCS += src/maxctl/maxctl.c src/maxctl/max_parser.c $(PARSER)

OBJS = $(SRCS:.c=.o)

MAIN = maxctl

#
# The following part of the makefile is generic; it can be used to 
# build any executable just by changing the definitions above and by
# deleting dependencies appended to the file from 'make depend'
#

.PHONY: all parser depend clean

all: $(MAIN) maxlogd
	@echo  Build OK!

$(MAIN): $(OBJS) 
	$(CC) $(CFLAGS) $(INCLUDES) -o $(MAIN) $(OBJS) $(LFLAGS) $(LIBS)

.c.o:
	$(CC) $(CFLAGS) $(INCLUDES) -c $<  -o $@

parser: $(PARSER)

$(PARSER): $(PARSEY)
	yacc -p max -o $(PARSER) $(PARSEY)

maxlogd: src/maxlogd/maxlogd.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< -lsqlite3 -lcrypto

clean:
	$(RM) $(OBJS) *.o *~ $(MAIN) maxlogd src/maxlogd/maxlogd

depend: $(SRCS)
	makedepend $(INCLUDES) $^

# DO NOT DELETE THIS LINE -- make depend needs it

