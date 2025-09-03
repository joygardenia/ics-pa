#***************************************************************************************
# Copyright (c) 2014-2024 Zihao Yu, Nanjing University
#
# NEMU is licensed under Mulan PSL v2.
# You can use this software according to the terms and conditions of the Mulan PSL v2.
# You may obtain a copy of Mulan PSL v2 at:
#          http://license.coscl.org.cn/MulanPSL2
#
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
# EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
# MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
#
# See the Mulan PSL v2 for more details.
#**************************************************************************************/

NAME = gen-expr
SRCS = gen-expr.c
include $(NEMU_HOME)/scripts/build.mk
editor = gcc
CFLAGS = -I$(NEMU_HOME)/include \
         -I$(NEMU_HOME)/include/generated \
         -I$(NEMU_HOME)/include/config \
         -I$(NEMU_HOME)/include/cpu \
         -I$(NEMU_HOME)/include/device \
         -I$(NEMU_HOME)/include/memory

#$(NAME): $(SRCS)
#	$(editor) $(CFLAGS) $< -g -O0 -o $@
print:
	@echo LD=$(LD)
	@echo OBJS=$(OBJS)
	@echo LDFLAGS=$(LDFLAGS)
	@echo ARCHIVES=$(ARCHIVES)
	@echo LIBS=$(LIBS)





