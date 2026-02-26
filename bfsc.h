/*
	Copyright (C) 2025

	This file is part of 'bfsc'

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
#ifndef BFT_H
#define BFT_H

#include "66/66vec.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#define THROW_ERR(msg, vec, ...)                                              \
  do                                                                          \
	{                                                                         \
	  fprintf (stderr, "\033[1;31m" msg "\033[0m\n", ##__VA_ARGS__);          \
	  _66v_t_tokenseq_free (&vec);                                            \
	  exit (EXIT_FAILURE);                                                    \
	}                                                                         \
  while (0)

#define THROW_ERR_AT(i, msg, vec, ...)                                        \
  do                                                                          \
	{                                                                         \
	  fprintf (stderr, "\033[1;31merror in %lu: " msg "\033[0m\n", i,         \
			   ##__VA_ARGS__);                                                \
	  _66v_t_tokenseq_free (&vec);                                            \
	  exit (EXIT_FAILURE);                                                    \
	}                                                                         \
  while (0)

typedef struct tokenseq
{
  char	 op;
  size_t len;
} t_tokenseq;

_66vec_default_impl (t_tokenseq);

void emit (_66v_t_tokenseq_t *v, bool w, size_t stsize, size_t l, bool x,
		   bool turbo, int f);
void emit_heap (_66v_t_tokenseq_t *v, size_t stsize, size_t l, bool x, int f);
void optimize (_66v_t_tokenseq_t *v, size_t l);
_66v_t_tokenseq_t lex (const char *src, bool strict, bool dmp, size_t *ss);
char			 *read_file (const char *name, bool x, bool can, bool intr);
#endif
