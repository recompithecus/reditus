TARGET_EXEC:=smw

SRCS:=$(wildcard smb1/*.c smbll/*.c src/*.c src/snes/*.c) third_party/gl_core/gl_core_3_1.c \
  $(wildcard third_party/rcheevos/src/*.c third_party/rcheevos/src/rcheevos/*.c third_party/rcheevos/src/rapi/*.c third_party/rcheevos/src/rhash/*.c)
OBJS:=$(SRCS:%.c=%.o)

PYTHON:=/usr/bin/env python3
CFLAGS:=$(if $(CFLAGS),$(CFLAGS),-O2 -fno-strict-aliasing -Werror )
CFLAGS:=${CFLAGS} $(shell sdl2-config --cflags) -DSYSTEM_VOLUME_MIXER_AVAILABLE=0 -I. -Ithird_party/rcheevos/include -DRC_DISABLE_LUA

ifeq (${OS},Windows_NT)
    WINDRES:=windres
#    RES:=sm.res
    SDLFLAGS:=-Wl,-Bstatic $(shell sdl2-config --static-libs)
else
    SDLFLAGS:=$(shell sdl2-config --libs) -lm
endif

.PHONY: all clean clean_obj test

test: tests/screen_shape_test tests/smw_screen_kind_test tests/motion_clock_test tests/collect_test tests/qol_test tests/rewind_test tests/companion_test tests/qol_menu_test
	./tests/qol_test
	./tests/qol_menu_test
	./tests/rewind_test
	./tests/companion_test
	./tests/screen_shape_test
	./tests/smw_screen_kind_test
	./tests/motion_clock_test
	./tests/collect_test

tests/collect_test: tests/collect_test.c src/collect.c src/collect.h src/collect_layout.c src/collect_layout.h
	$(CC) -O2 -I. -o $@ tests/collect_test.c src/collect.c src/collect_layout.c

tests/rewind_test: tests/rewind_test.c src/rewind.c src/rewind.h
	$(CC) -O2 -I. -o $@ tests/rewind_test.c src/rewind.c

tests/companion_test: tests/companion_test.c src/companion_proto.c src/companion_proto.h
	$(CC) -O2 -I. -o $@ tests/companion_test.c src/companion_proto.c

tests/qol_menu_test: tests/qol_menu_test.c src/qol_menu_layout.c src/settings_registry.c src/ini_rewrite.c
	$(CC) -O2 -I. -o $@ tests/qol_menu_test.c src/qol_menu_layout.c src/settings_registry.c src/ini_rewrite.c

tests/qol_test: tests/qol_test.c src/qol.c src/qol.h
	$(CC) -O2 -I. -o $@ tests/qol_test.c src/qol.c

tests/screen_shape_test: tests/screen_shape_test.c src/screen_shape.c src/screen_shape.h
	$(CC) -O2 -I. -o $@ tests/screen_shape_test.c src/screen_shape.c

tests/smw_screen_kind_test: tests/smw_screen_kind_test.c src/smw_screen_kind.c src/smw_screen_kind.h
	$(CC) -O2 -I. -o $@ tests/smw_screen_kind_test.c src/smw_screen_kind.c

tests/motion_clock_test: tests/motion_clock_test.c src/motion_clock.c src/motion_clock.h
	$(CC) -O2 -I. -o $@ tests/motion_clock_test.c src/motion_clock.c -lm

all: $(TARGET_EXEC) smw_assets.dat
$(TARGET_EXEC): $(OBJS) $(RES)
	$(CC) $^ -o $@ $(LDFLAGS) $(SDLFLAGS)

src/smw_00.o: $(wildcard src/smw_00_*.inc)
src/smw_01.o: $(wildcard src/smw_01_*.inc)

%.o : %.c
	$(CC) -c $(CFLAGS) $< -o $@

#$(RES): src/platform/win32/smw.rc
#	@echo "Generating Windows resources"
#	@$(WINDRES) $< -O coff -o $@

smw_assets.dat:
	@echo "Extracting game resources"
	$(PYTHON) assets/restool.py

clean: clean_obj clean_gen
clean_obj:
	@$(RM) $(OBJS) $(TARGET_EXEC)
clean_gen:
	@$(RM) $(RES) smw_assets.dat
	@rm -rf assets/__pycache__
