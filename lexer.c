/*
 * bfsc.c - bfsc :: lex
 *
 * lexical analizer and run-length encoder for bfsc.
 *
 * this is too branch heavy.
 *
 * Author: Jaime Castro Enrique.
 */

#include "bfsc.h"

#define COLOR_GREEN "\033[32m"
#define COLOR_RESET "\033[0m"

char *
read_file (const char *name, bool x, bool can, bool intr)
{
  FILE *f = fopen (name, "rb");
  if (!f)
	{
	  fprintf (stderr, "unable to read %s\n", name);
	  return (NULL);
	}
  fseek (f, 0, SEEK_END);
  size_t fsize = (size_t)ftell (f);
  rewind (f);
  char *src = malloc (fsize + 1);
  if (!src)
	{
	  fprintf (stderr, "unable to allocate space for %s\n", name);
	  fclose (f);
	  return (NULL);
	}
  char	 c;
  size_t i = 0;
  while ((c = (char)fgetc (f)) != EOF)
	{
	  if (intr && c == '$')
		src[i++] = c;
	  if (x && (c == ';' || c == '&' || c == '='))
		src[i++] = c;
	  if (can && c == '?')
		src[i++] = c;
	  if (!(c == '>' || c == '<' || c == '+' || c == '-' || c == '.'
			|| c == ',' || c == '[' || c == ']'))
		continue;
	  src[i++] = c;
	}
  src[i] = 0;
  fclose (f);
  return (src);
}

_66v_t_tokenseq_t
lex (const char *src, bool strict, bool dmp, size_t *stsize)
{
  size_t			st		  = 0;
  char				curr	  = 0;
  char			   *start	  = 0;
  t_tokenseq		x		  = { 0 };
  t_tokenseq	   *prev	  = { 0 };
  _66v_t_tokenseq_t out		  = { 0 };
  const char	   *ogp		  = src;
  size_t			wc		  = 0;
  size_t			totalopts = 0;

  out						  = _66v_t_tokenseq_new (100, NULL);
  while (*src)
	{
	  curr	= *src;
	  start = (char *)src;
	  while (*src && *src == curr)
		src++;
	  x = (t_tokenseq){ .op = curr, .len = (size_t)(src - start) };
	  if (out.size > 0)
		prev = _66v_t_tokenseq_get_mut (&out, out.size);
	  if (prev && prev->op && prev->len)
		{
		  if (x.op == ']' && prev->op == '[')
			{
			  ssize_t diff = (ssize_t)(x.len - prev->len);
			  if (!diff)
				{
				  _66v_t_tokenseq_pop (&out);
				  continue;
				}
			  else if (diff > 0)
				{
				  x.len -= prev->len;
				  _66v_t_tokenseq_pop (&out);
				}
			  else
				{
				  prev->len -= x.len;
				  continue;
				}
			}
		  else if (((x.op == '+' && prev->op == '-')
					|| (x.op == '-' && prev->op == '+'))
				   && x.len == prev->len)
			{
			  _66v_t_tokenseq_pop (&out);
			  continue;
			}
		  else if ((x.op == '+' && prev->op == '-')
				   || (x.op == '-' && prev->op == '+')
				   || (x.op == '>' && prev->op == '<')
				   || (x.op == '<' && prev->op == '>'))
			{
			  ssize_t diff = (ssize_t)(prev->len - x.len);
			  if (diff > 0)
				prev->len = prev->len - x.len;
			  else
				{
				  size_t pl = prev->len;
				  *prev		= x;
				  prev->len = x.len - pl;
				}
			  continue;
			}
		}
	  totalopts += x.len;
	  if (x.op == '>')
		st += x.len;
	  _66v_t_tokenseq_push_back (&out, x);
	}
  ssize_t plevel = 0;
  for (size_t i = 0; i < out.size; i++)
	{
	  t_tokenseq *x2 = _66v_t_tokenseq_get_mut (&out, i);
	  if (x2->op == '[')
		plevel += (ssize_t)x2->len;
	  else if (x2->op == ']')
		{
		  plevel -= (ssize_t)x2->len;
		  if (plevel < 0)
			{
			  free ((char *)ogp);
			  THROW_ERR ("unmatched loop guards @ seq. %lu", out, i);
			}
		}
	  if (x2->op == '[' && i + 2 < out.size && (x2 + 1)->op != '-'
		  && (x2 + 1)->len == 1 && (x2 + 2)->op == ']')
		{
		  if (strict)
			{
			  free ((char *)ogp);
			  THROW_ERR_AT (i,
							"potential infinite loop [%c] detected in the "
							"code (run with --no-strict to ignore)",
							out, (x2 + 1)->op);
			}
		  else if (strict && wc < 5)
			{
			  fprintf (stderr,
					   "\033[1;33mWARNING: potential infinite loop [%c] "
					   "detected @ seq. %lu\033[0m\n",
					   (x2 + 1)->op, i);
			  ++wc;
			}
		}
	  if (x2->op == '[')
		{
		  size_t i2	  = i + 1;
		  bool	 hasm = false;
		  while (i2 < out.size)
			{
			  const t_tokenseq *y = _66v_t_tokenseq_get_mut (&out, i2);
			  if (y->op == ']')
				break;
			  if (y->op == '-')
				{
				  hasm = true;
				  break;
				}
			  i2++;
			}
		  if (strict && !hasm)
			{
			  free ((char *)ogp);
			  THROW_ERR_AT (i,
							"potential infinite loop (no '-') detected (run "
							"with --no-strict to ignore)",
							out);
			}
		  else if (!strict && !hasm && wc < 5)
			{
			  fprintf (stderr,
					   "\033[1;33mWARNING: potential dangerous loop (no '-' "
					   "in loop) detected @ seq. %lu\033[0m\n",
					   i);
			  ++wc;
			}
		  if (wc == 5)
			{
			  fprintf (stderr,
					   "\033[1;33mExceeded max number warnings\033[0m\n");
			  ++wc;
			}
		}

	  if (dmp)
		fprintf (stderr, "op: %c, len: %lu\n", x2->op, x2->len);
	}
  if (plevel != 0)
	{
	  free ((char *)ogp);
	  THROW_ERR ("unmatched loop guards", out);
	}
  fprintf (stderr,
		   COLOR_GREEN "Compacted %lu operations into %lu\n" COLOR_RESET,
		   totalopts, out.size);
  if (st > *stsize)
	*stsize = st;
  return (free ((char *)ogp), out);
}
