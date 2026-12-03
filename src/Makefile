CC      = g++
PROF    = 
# Set to -DMCCP for MCCP support, or -DNO_MCCP / empty to disable
DBUGFLG = -DMCCP
SYSROOT_DIR ?= /var/tmp/swrip-sysroot
ifneq ($(wildcard $(SYSROOT_DIR)/sysroot/usr/include/zlib.h),)
  SYSROOT_CFLAGS = -isystem $(SYSROOT_DIR)/sysroot/usr/include -isystem $(SYSROOT_DIR)/sysroot/usr/include/x86_64-linux-gnu
else
  SYSROOT_CFLAGS =
endif
ifneq ($(wildcard $(SYSROOT_DIR)/lib/libz.so),)
  SYSROOT_LFLAGS = -L$(SYSROOT_DIR)/lib -Wl,-rpath,/usr/lib/x86_64-linux-gnu
else
  SYSROOT_LFLAGS =
endif
C_FLAGS = -g3 -Wall -Wextra -Wformat=2 -Wshift-overflow=2 -Wimplicit-fallthrough=2 -Werror -fno-omit-frame-pointer -MMD -MP -Wno-write-strings -fsanitize=address,undefined $(PROF) $(DBUGFLG) $(SYSROOT_CFLAGS)
L_FLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer $(PROF) $(SYSROOT_LFLAGS)

C_FILES = act_comm.c act_info.c act_move.c act_obj.c act_wiz.c boards.c \
	  build.c clans.c comm.c comments.c const.c db.c fight.c \
	  handler.c hashstr.c id.c interp.c magic.c makeobjs.c \
	  misc.c mud_comm.c mud_prog.c krearena.c player.c \
	  reset.c save.c shops.c skills.c special.c tables.c track.c update.c \
	  space.c space2.c bounty.c swskills.c alias.c grub.c mapper.c templateparse.c \
	  trivia.c gmcp.c olc.c olc2.c olc2_world.c olc2_sys.c craft.c

O_FILES = $(C_FILES:.c=.o)

H_FILES = mud.h alias.h bet.h craft.h olc.h space2.h trivia.h

all: swrip
	mkdir -p ../bin
	mv swrip ../bin/swrip

swrip: $(O_FILES)
	rm -f swrip
	$(CC) $(L_FLAGS) -o swrip $(O_FILES)  -lz -lm -lssl -lcrypto -lcrypt
	chmod g+w swrip
	chmod g+w $(O_FILES)

.c.o:
	$(CC) -c $(C_FLAGS) $< -o $@

clean:
	rm -f $(O_FILES) $(O_FILES:.o=.d) swrip

test:
	python3 -B ../tests/e2e/run_e2e.py --tier all --mode gate

.PHONY: all clean test

-include $(O_FILES:.o=.d)
