CC = gcc
AR = gcc-ar

GENERIC_CFLAGS = -Iaoclib -Ilib -Wall -Wextra -Wformat -Wshadow -Wpointer-arith -Wcast-qual -Wmissing-prototypes -Werror -Wsuggest-attribute=pure -Wsuggest-attribute=const -Wsuggest-attribute=noreturn -Wsuggest-attribute=format -Wsuggest-attribute=cold -Wsuggest-attribute=malloc -std=c17 -march=native
CFLAGS = $(GENERIC_CFLAGS) -Ofast -flto
DEBUG_CFLAGS = $(GENERIC_CFLAGS) -Og -g -DDEBUG -fsanitize=address -fsanitize=undefined
GDB_CFLAGS = $(GENERIC_CFLAGS) -Og -g -DDEBUG
PROFILE_CFLAGS = $(CFLAGS) -g -fno-omit-frame-pointer

LDFLAGS = -Ofast -flto
DEBUG_LDFLAGS = -Og -g -fsanitize=address -fsanitize=undefined
GDB_LDFLAGS = -Og -g
PROFILE_LDFLAGS = $(LDFLAGS) -g -fno-omit-frame-pointer

LDLIBS =

ZIG = zig build-obj
GENERIC_ZIGFLAGS = -mcpu=native -fPIC
ZIGFLAGS = -O ReleaseFast $(GENERIC_ZIGFLAGS) -fstrip
DEBUG_ZIGFLAGS = -O Debug  $(GENERIC_ZIGFLAGS) -fno-strip -fno-omit-frame-pointer
GDB_ZIGFLAGS = $(DEBUG_ZIGFLAGS)
PROFILE_ZIGFLAGS = -O ReleaseFast $(GENERIC_ZIGFLAGS) -fno-strip -fno-omit-frame-pointer

aoclib/md5_rel.o: aoclib/md5.zig
	$(ZIG) $< $(ZIGFLAGS) -femit-bin=$@
aoclib/md5_dbg.o: aoclib/md5.zig
	$(ZIG) $< $(DEBUG_ZIGFLAGS) -femit-bin=$@
aoclib/md5_gdb.o: aoclib/md5.zig
	$(ZIG) $< $(GDB_ZIGFLAGS) -femit-bin=$@
aoclib/md5_prf.o: aoclib/md5.zig
	$(ZIG) $< $(PROFILE_ZIGFLAGS) -femit-bin=$@

aoclib/aoclib_rel.o: aoclib/aoclib.c aoclib/aoclib.h
	$(CC) $(CFLAGS) -c $< -o $@
aoclib/aoclib_dbg.o: aoclib/aoclib.c aoclib/aoclib.h
	$(CC) $(DEBUG_CFLAGS) -c $< -o $@
aoclib/aoclib_gdb.o: aoclib/aoclib.c aoclib/aoclib.h
	$(CC) $(GDB_CFLAGS) -c $< -o $@
aoclib/aoclib_prf.o: aoclib/aoclib.c aoclib/aoclib.h
	$(CC) $(PROFILE_CFLAGS) -c $< -o $@

aoclib/aoclib_%.a: aoclib/aoclib_%.o aoclib/md5_%.o
	$(AR) rcs $@ $^

.SECONDARY: aoclib/aoclib_rel.a \
            aoclib/aoclib_dbg.a \
            aoclib/aoclib_gdb.a \
            aoclib/aoclib_prf.a

.DEFAULT: aoclib/aoclib_rel.a

# Object files may be compiled using:
#
#  * Release flags, which disable sanitizers and enable optimizations,
#    asuming the program will not encounter unexpected cases (asserts
#    become no ops)
#
#  * DBG flags, which enable sanitizers and allow detecting various
#    errors and bugs easily during runtime thanks to assertions
#    (asserts become aborts)
#
#  * GDB flags, which disable sanitizers and allow debugging under
#    tools like GDB, keeping the debug mode for assertions (asserts
#    are still aborts)
#
#  * Profiling flags, which are identical to release flags but retain
#    debug symbols.

%_rel.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
%_dbg.o: %.c
	$(CC) $(DEBUG_CFLAGS) -c $< -o $@
%_gdb.o: %.c
	$(CC) $(GDB_CFLAGS) -c $< -o $@
%_prf.o: %.c
	$(CC) $(PROFILE_CFLAGS) -c $< -o $@


KNOTHASH := $(addprefix 2017/,10 14)

$(addsuffix _rel,$(KNOTHASH)): 2017/knothash_rel.o
$(addsuffix _dbg,$(KNOTHASH)): 2017/knothash_dbg.o
$(addsuffix _gdb,$(KNOTHASH)): 2017/knothash_gdb.o
$(addsuffix _prf,$(KNOTHASH)): 2017/knothash_prf.o


INTCODE := $(addprefix 2019/,13 15 17 19 21 23 25)

$(addsuffix _rel,$(INTCODE)): 2019/intcode_rel.o
$(addsuffix _dbg,$(INTCODE)): 2019/intcode_dbg.o
$(addsuffix _gdb,$(INTCODE)): 2019/intcode_gdb.o
$(addsuffix _prf,$(INTCODE)): 2019/intcode_prf.o


%_rel: %_rel.o aoclib/aoclib_rel.a
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@
%_dbg: %_dbg.o aoclib/aoclib_dbg.a
	$(CC) $(DEBUG_LDFLAGS) $^ $(LDLIBS) -o $@
%_gdb: %_gdb.o aoclib/aoclib_gdb.a
	$(CC) $(GDB_LDFLAGS) $^ $(LDLIBS) -o $@
%_prf: %_prf.o aoclib/aoclib_prf.a
	$(CC) $(PROFILE_LDFLAGS) $^ $(LDLIBS) -o $@
