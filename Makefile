
# Copyright (C) 2025
#
# This file is part of 'bfsc'
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

CC      =	cc
CFLAGS  =	-Wall -Wextra -Werror -Wno-unused-result \
			-O3 -march=native -flto -funroll-loops   \
			-pipe -DNDEBUG -Wl,-s -Wl,-z,now -Wl,--gc-sections -Wl,-O3
INCLUDE  =	-I.
SRC     =	bfsc.c emmiters.c optm.c lexer.c
OUT     =	bfsc

.PHONY: all clean fclean re

all: $(OUT)

$(OUT): $(SRC) $(LIBLFC)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	@rm -f $(OUT)

fclean: clean
	@rm -f $(OUT)

re: fclean all
