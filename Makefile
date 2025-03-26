# Copyright (C) 2025 Yaroslav Granowski
#
# This file is part of Crystallect.
# Crystallect is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published
# by the Free Software Foundation, either version 3 of the License,
# or (at your option) any later version.
# Crystallect is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty
# of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
# See the GNU General Public License for more details.
# You should have received a copy of the GNU General Public License along
# with Crystallect. If not, see <https://www.gnu.org/licenses/>.

VERSION=0.0.1
DATE_STRING = $(shell date +%Y-%m-%d)
THIS_DIR = $(shell pwd)

all: bins


bin-list = crystallect example-avl

bin:
	mkdir -p bin

tmp/dep:
	mkdir -p tmp/dep

tmp/obj:
	mkdir -p tmp/obj

clean:
	rm -rf tmp/obj tmp/dep bin

bins: $(foreach f,$(bin-list),bin/$f) |bin



#Sources for binaries:

crystallect/src=src/aggregator.cpp\
		src/AggregatorApplyStep.cpp\
		src/AggregatorCommons.cpp\
		src/AggregatorHistory.cpp\
		src/AggregatorMatches.cpp\
		src/AggregatorPaint.cpp\
		src/AggregatorPorts.cpp\
		src/AggregatorUpgradeNode.cpp\
		src/AggregatorValidate.cpp\
		src/axiom-editor.cpp\
		src/Font.cpp\
		src/index.cpp\
		src/IndexFork.cpp\
		src/input.cpp\
		src/main.cpp\
		src/names.cpp\
		src/pattern2.cpp\
		src/PaintTree.cpp\
		src/ParsePattern.cpp\
		src/PermutationGroup.cpp\
		src/utils.cpp\
		src/varnamer.cpp\
		src/VarStage.cpp\
		src/workspace.cpp

example-avl/src=examples/avl/main.cpp\
		examples/avl/generated.cpp\
		src/utils.cpp

#Dependencies for sources:

src/Font.cpp/uses = freetype
src/input.cpp/uses = SDL2 freetype
src/PaintTree.cpp/uses = SDL2 freetype
src/main.cpp/uses = SDL2 freetype
src/workspace.cpp/uses = SDL2

#externals = SDL2 ginac png

SDL2/gcc = -ISDL2 -DUSE_SDL
SDL2/ld  = -lSDL2 -lSDL2_ttf

freetype/gcc = -I/usr/include/freetype2
freetype/ld = -lfreetype

src-list=$(sort $(foreach b,$(bin-list),$($b/src)))
src-c-list=$(sort $(foreach b,$(bin-list),$($b/src-c)))

dir-list=$(sort $(dir $(foreach s,$(src-list), tmp/obj/$s.o tmp/dep/$s.d) $(foreach b,$(bin-list),bin/$b)))

compile_options=$(foreach f,$($1/uses),$($f/gcc)) -I. -O0 -DDEBUG  -march=native -pipe

link_options=$(foreach g,$(sort $(foreach f,$($1/src) $($1/src-c),$($f/uses))),$($g/ld))

extract_deps=$(strip $(filter-out \ ,$(filter-out %:,$(sort $(file < tmp/dep/$1.d))))) \
             $(foreach f,$($1/uses),$($f/deps))


define rule_for_dir=
$1:
	mkdir -p $1
endef


$(foreach d,$(dir-list),$(eval $(call rule_for_dir,$d)))



define rule_for_cpp=

tmp/dep/$1.d: Makefile $1 | $(dir tmp/dep/$1.d)
	g++ -MM -MF tmp/dep/$1.d -MT tmp/obj/$1.o $$(call compile_options,$1) $1

tmp/obj/$1.o: Makefile tmp/dep/$1.d $(call extract_deps,$1) | $(dir tmp/obj/$1.o)
	g++ -fmax-errors=3 -c -o tmp/obj/$1.o $$(call compile_options,$1) $1

endef

define rule_for_c=

tmp/dep/$1.d: Makefile src/$1 | $(dir tmp/dep/$1.d)
	gcc -MM -MF tmp/dep/$1.d -MT tmp/obj/$1.o $$(call compile_options,$1) $1

tmp/obj/$1.o: Makefile tmp/dep/$1.d $(call extract_deps,$1) | $(dir tmp/obj/$1.o)
	gcc -fmax-errors=3 -c -o tmp/obj/$1.o $$(call compile_options,$1) $1

endef


define rule_for_bin=

bin/$1: Makefile $(foreach d,$($1/src) $($1/src-c),tmp/obj/$d.o) | bin
	g++ -O2 -o bin/$1 $(call link_options,$1) $(foreach d,$($1/src) $($1/src-c),tmp/obj/$d.o)

endef



$(foreach f,$(src-list),$(eval $(call rule_for_cpp,$f)))

$(foreach f,$(src-c-list),$(eval $(call rule_for_c,$f)))

$(foreach b,$(bin-list),$(eval $(call rule_for_bin,$b)))

$(foreach b,$(bin-list),$(eval $(call rule_for_arch,$b)))


ARCH_NAME= ~/arch/crystallect-$(DATE_STRING).tar.xz
RELEASE_NAME= crystallect-$(VERSION).tar.xz

arch: $(ARCH_NAME)
release: $(RELEASE_NAME)

$(ARCH_NAME): Makefile src/* examples/* doc/crystallect.tm doc/img/*
	tar --xz -cf $(ARCH_NAME) Makefile src examples doc/crystallect.tm doc/img/*
$(RELEASE_NAME): Makefile src/* examples/* doc/* LICENSE fonts/*
	tar --xz -cf $(RELEASE_NAME) Makefile src examples doc LICENSE fonts

examples/avl/generated.cpp examples/avl/generated.h: Makefile bin/crystallect examples/avl/avl.cry
	bin/crystallect --data=examples/avl/avl.cry --code-cpp=examples/avl/generated.cpp --code-h=examples/avl/generated.h --code-include=main.h

