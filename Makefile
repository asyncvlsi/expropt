#-------------------------------------------------------------------------
#
#  Copyright (c) 2021 Rajit Manohar
#
#  This program is free software; you can redistribute it and/or
#  modify it under the terms of the GNU General Public License
#  as published by the Free Software Foundation; either version 2
#  of the License, or (at your option) any later version.
#
#  This program is distributed in the hope that it will be useful,
#  but WITHOUT ANY WARRANTY; without even the implied warranty of
#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#  GNU General Public License for more details.
#
#  You should have received a copy of the GNU General Public License
#  along with this program; if not, write to the Free Software
#  Foundation, Inc., 51 Franklin Street, Fifth Floor,
#  Boston, MA  02110-1301, USA.
#
#-------------------------------------------------------------------------
#LIB=libexpropt_$(EXT).a
SHLIB=libexpropt_sh_$(EXT).so
TARGETS=expr_cache.$(EXT)

TARGETLIBS=$(SHLIB) \
	act_extsyn_yosys.so \
	act_extsyn_abc.so \
	act_extsyn_genus.so

TARGETINCS=expr_cache.h expropt.h expr_info.h expr_profile.h

TARGETINCSUBDIR=act

TARGETCONF=expropt.conf

CPPSTD=c++20

OBJS2=expr_cache.o expropt.o verilog.o abc_api.o expr_profile.o

OBJS=$(OBJS2) main.o

RLIBS := -labc -lsqlite3
RLIBS_SO := $(ACT_HOME)/lib/libabc.so -lsqlite3

SHOBJS=$(OBJS2:.o=.os)

SRCS= $(OBJS2:.o=.cc) main.cc

include $(ACT_HOME)/scripts/Makefile.std

$(TARGETS): main.o $(SHLIB)
	$(CXX) $(SH_EXE_OPTIONS) $(CFLAGS) main.o -o $(TARGETS) $(SHLIBACT) -lexpropt_sh -lsqlite3 -lz

$(LIB): $(OBJS) 
	ar ruv $(LIB) $(OBJS)
	$(RANLIB) $(LIB)

$(SHLIB): $(SHOBJS) 
	$(ACT_HOME)/scripts/linkso $(SHLIB) $(SHOBJS) $(SHLIBACT) $(RLIBS_SO)

act_extsyn_yosys.so: yosys.os
	$(ACT_HOME)/scripts/linkso act_extsyn_yosys.so yosys.os expr_profile.os $(SHLIBACT)

act_extsyn_abc.so: abc.os abc_api.os
	$(ACT_HOME)/scripts/linkso act_extsyn_abc.so abc.os abc_api.os $(SHLIBACT) $(RLIBS_SO)

act_extsyn_genus.so: genus.os exproptcommercial.os
	$(ACT_HOME)/scripts/linkso act_extsyn_genus.so genus.os exproptcommercial.os expr_profile.os $(SHLIBACT)

SUBDIRS=example

debug:
	@if [ -d $(EXT) -a -f $(EXT)/expropt.o ] ; \
	then \
		(mv $(EXT)/expropt.o expropt.o); \
	fi

-include Makefile.deps

#
# Synthesis profile templates: profiles/<tech>/* is installed into
# $ACT_HOME/conf/<tech>/expropt_profiles/ as part of "make install"
#
PROFILE_TECHS=$(notdir $(wildcard profiles/*))

install: install_profiles

install_profiles:
	@for t in $(PROFILE_TECHS); do \
		mkdir -p $(INSTALLCONF)/$$t/expropt_profiles; \
		for f in profiles/$$t/*; do \
		$(ACT_HOME)/scripts/install $$f $(INSTALLCONF)/$$t/expropt_profiles/`basename $$f`; \
		done; \
	done
