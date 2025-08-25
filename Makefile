#########################################################################
#  PROGNAME: Executable name                                            #
#        CC: Compiler to use                                            #
#     FLAGS: Compiler flags                                             #
#     DLBIS: Dynamic libraries used                                     #
#   TESTDIR: Test directory, here you put the tests files               #
# TESTFILES: Name of the tests that will be compiled and executed       #
#   DEFINES: Defines to add at compile time in source files             #
#    BINDIR: Directory for executable files                             #
#    OBJDIR: Directory for object files                                 #
#    SRCDIR: Directory for source files                                 #
#    ICLDIR: Directory for headers files                                #
#     FILES: Used files to commpile the project, without the extension  #
#      MAIN: File with the main function, without the extension         #
#  MDEPENDS: Any extra dependency to compiale MAIN file                 #
###################  Auto variables DON'T TOUCH THEM  ###################
#  DDEFINES: Add -D to DEFINES words for using as compiler flags        #
#    DDLIBS: Add -l to DLIBS words for using as compiler flags          #
#  FILESOBJ: List of files that contains FILES and MAIN file            #
#      OBJS: Fullname of the object files                               #
#  TESTOBJS: Fullname of the object files for tests                     #
#     TESTS: Fullname of the executable tests                           #
#       EXE: Fullname of the executable program                         #
#########################################################################
PROGNAME = micride
CC       = gcc
FLAGS    = -Wall -Wextra -Wconversion -std=c11
DLIBS    = m
TESTDIR  = test
TESTFILES= vector playground
DEFINES  =
BINDIR   = bin
OBJDIR   = obj
SRCDIR   = src
ICLDIR   = include
FILES    = containers/vector examples/hot-reload stb/stb_ds arena/arena
MAIN     = main
MDEPENDS = include/tools/hot-reload.h

#########################################################################
####                 Auto variables DON'T TOUCH THEM                 ####
#########################################################################
BUILD   ?= dev 		#pro|dev
ifeq ($(strip $(BUILD)),dev)
	FLAGS += -Og -g -fsanitize=address,leak,undefined
else ifeq ($(strip $(BUILD)),pro) #pro
	FLAGS += -O2
endif
ifeq ($(OS),Windows_NT)
    DYLEX = dll
else
    DYLEX = so
endif
MODE    ?= dynamic 	#static|dynamic|hot-reload
ifeq ($(strip $(MODE)),hot-reload)
    DEFINES += HOT_RELOAD
    DEFINES += DYLEX=$(DYLEX)
    DLIBS   += dl
    FLAGS   += -fPIC -Wl,--dynamic-list-data
endif
DEFINES += SRCDIR=$(SRCDIR)
DEFINES += OBJDIR=$(OBJDIR)
DDEFINES = $(addprefix -D, $(DEFINES))
DDLIBS   = $(addprefix -l, $(DLIBS))
FILESOBJ = $(MAIN) $(FILES)
OBJS 	 = $(addsuffix .o, $(addprefix $(OBJDIR)/, $(FILESOBJ)))
TESTOBJS = $(addsuffix .o, $(addprefix $(OBJDIR)/, $(TESTFILES)))
TESTS    = $(addsuffix .test, $(addprefix $(BINDIR)/, $(TESTFILES)))
HRDLIBS  = $(addsuffix .$(DYLEX), $(addprefix $(OBJDIR)/, $(FILESOBJ)))
TOOL 	 =
EXE      = $(BINDIR)/$(PROGNAME)
ARNLIBV  = ab625dd3ac0df8c6d82cbbcd1d8fb976ecb8b9c8
STBLIBV  = f58f558c120e9b32c217290b80bad1a0729fbb2c
STBLIBH  = stb_ds.h
RAYLIBV  = 5.0
RAYLIBH  = raylib.h raymath.h rlgl.h
RAYLIB   = raylib/src/libraylib.a
.IGNORE: clean clean-raylib clean-tests # Possible that it isn't necessary

# Build the whole project, creating the executable
build: configure $(EXE)
	@echo Building using mode $(MODE)
	@echo Operating System \"$(OS)\" - $(DYLEX)

.PHONY: build

configure: raylib stb arena #cunit

.PHONY: configure

# Build docs from markdown files
docs: README.pdf

.PHONY: docs

%.pdf: %.md
	pandoc $< -o $@

ifeq ($(MODE),hot-reload)
$(EXE): $(HRDLIBS) | $(BINDIR)
	$(CC) $(FLAGS) -o $(EXE) $(OBJS) $(RAYLIB) $(DDLIBS)
else
$(EXE): $(OBJS) | $(BINDIR)
	$(CC) $(FLAGS) -o $(EXE) $(OBJS) $(RAYLIB) $(DDLIBS)
endif

# How to build MAIN object file
$(OBJDIR)/$(MAIN).o: $(SRCDIR)/$(MAIN).c $(MDEPENDS)
	$(CC) $(FLAGS) $(DDEFINES) -c $< -o $@ -I$(ICLDIR)

# How to build the rest of object files
$(OBJDIR)/%.o: $(SRCDIR)/%.c $(ICLDIR)/%.h
	$(CC) $(FLAGS) $(DDEFINES) -c $< -o $@ -I$(ICLDIR)

# How to build dynamic libraries for hot-reloading or other purpuses
$(OBJDIR)/%.$(DYLEX): $(OBJDIR)/%.o
	$(CC) $< -shared -o $@

# How to build test executable, include all object files but not main object file
$(BINDIR)/%.test: $(addsuffix .o, $(addprefix $(OBJDIR)/, $(FILES))) $(TESTDIR)/%.c
	$(CC) $(FLAGS) -Wno-unused-parameter -Wno-missing-field-initializers -Wno-unused-function $^ -o $@ -I$(ICLDIR)

# Create all executable tests
tests: configure $(TESTS)

.PHONY: tests

# Run a particular test
# You must specify the test on TEST parameter
# Example:
# 	make check TEST=bin/vector.test
check: $(TEST)
	$(TOOL) $(TEST)

.PHONY: check

# Run tests
checks: tests
	$(foreach test,$(TESTS),$(TOOL) $(test);)

.PHONY: checks

# Dependance of existence
# It's needed in order create directories and subdirectories for object files
$(OBJS): | $(OBJDIR) $(dir $(OBJS))

# Rules to make directories if they not exists
# - For BINDIR
$(BINDIR):
	mkdir -p $(BINDIR)

# - For OBJDIR
$(OBJDIR):
	mkdir -p $(OBJDIR)

# - For OBJDIR subdirectories
$(OBJDIR)/%:
	mkdir -p $@

# - For raylib library
raylib:
	git clone --depth 1 https://github.com/raysan5/raylib.git raylib -b $(RAYLIBV)
	cd raylib/src/ && $(MAKE) PLATFORM=PLATFORM_DESKTOP
	mkdir include/raylib/
	cp $(addprefix raylib/src/, $(RAYLIBH)) include/raylib/

# - For CUnit framework
#cunit:
#	git clone https://gitlab.com/cunity/cunit cunit -b 3.4.4

# - For STB framework
# For now we are going to use the last commit and fixed until need to update
stb:
	git clone https://github.com/nothings/stb stb
	cd stb && git checkout $(STBLIBV)
	mkdir include/stb/
	cp $(addprefix stb/, $(STBLIBH)) include/stb/

# - For arena functionality
arena:
	git clone https://github.com/tsoding/arena arena
	cd arena && git checkout $(ARNLIBV)
	mkdir include/arena/
	cp arena/arena.h include/arena/

# Execute the program
run: build
	$(TOOL) $(EXE)

.PHONY: run

# Execute the program using several tools
# Invoke this recipe before 'run'
# Example:
# 	make gdb run
valgrind:
	$(eval TOOL=valgrind)

.PHONY: valgrind

gdb:
	$(eval TOOL=gdb --tui --args)

.PHONY: gdb

strace:
	$(eval TOOL=strace)

.PHONY: strace

memusage:
	$(eval TOOL=memusage)

.PHONY: memusage

time:
	$(eval TOOL=time -p)

.PHONY: time

# Clean object files to force their creation
CL_FILES=$(wildcard $(OBJDIR)/*.o) $(wildcard $(OBJDIR)/*.so) $(wildcard EXE)
clean: clean-tests
ifneq ($(CL_FILES),)
	rm $(CL_FILES)
endif

.PHONY: clean

CL_RFILES=$(wildcard raylib/) $(wildcard include/raylib/)
clean-raylib:
ifneq ($(CL_RFILES),)
	rm -rf $(CL_RFILES)
endif

.PHONY: clean-raylib

CL_SFILES=$(wildcard stb/) $(wildcard include/stb/)
clean-stb:
ifneq ($(CL_SFILES),)
	rm -rf $(CL_SFILES)
endif

.PHONY: clean-stb

CL_TFILES=$(wildcard $(BINDIR)/*.test)
clean-tests:
ifneq ($(CL_TFILES),)
	rm $(CL_TFILES)
endif

.PHONY: clean-tests
