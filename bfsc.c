/*
 * bfsc.c - bfsc :: main
 *
 * Entry point of bfsc;
 *
 * Author: Jaime Castro Enrique.
 */

#include "bfsc.h"

static inline void
phelp (void)
{
  _66_WRITEMSG (
	  "bfsc - Brainfuck superset compiler\n"
	  "---------------------------------------------------\n"
	  "Usage:\n"
	  "  ./bfsc <input.b> [output] [options]\n"
	  "\n"
	  "Arguments:\n"
	  "  <input.b>             Brainfuck source file (required)\n"
	  "  [output]              Output binary name (optional)\n"
	  "                        Default: bfout\n"
	  "\n"
	  "Options:\n"
	  "  --no-strict           Disable compile-time loop validation\n"
	  "  --no-wrap             Disable tape wraparound (exits on overflow)\n"
	  "  --heap                Use dynamic memory instead of fixed-size tape\n"
	  "  --turbo               Skip all bounds checks (manual pointer "
	  "safety)\n"
	  "  --x                   Enable syscall emit mode using \';\' bytes\n"
	  "  --allow-canary        Enable \'\?\' and \'\?\?\' debug markers + "
	  "memory dump\n"
	  "  --allow-intrinsics    Enable \'$\' for memset, math, and other "
	  "builtins\n"
	  "  --stacksize=N         Initial tape size (default: 65536 bytes)\n"
	  "  --opt-level=N         Optimizer passes (0 = off, >0 = enabled)\n"
	  "  --dmp-tok             Dump token stream before compilation (debug)\n"
	  "  --help                Show this help message and exit\n"
	  "\n"
	  "Output:\n"
	  "  Produces .c and native binary using GCC or Clang (fallback "
	  "supported)\n"
	  "\n"
	  "Examples:\n"
	  "  ./bfsc hello.b hello           # compile to ./hello\n"
	  "  ./bfsc code.b --heap           # dynamic memory mode\n"
	  "  ./bfsc syscall.b --x           # emit + exec syscall shellcode\n"
	  "  ./bfsc file.b --stacksize=0    # compile error: invalid size\n"
	  "\n"
	  "Suggestions:\n"
	  "  - Fastest:             --no-wrap --opt-level=1 --turbo\n"
	  "  - Mid‑range:           --heap\n"
	  "  - Shellcode mode:      --x with \';;;;;;\' to emit 6‑byte syscall\n"
	  "  - Safe default:        no flags\n");
}

void
compile_c (char *name, int fd_read)
{
  pid_t pid = fork ();
  if (pid == -1)
	{
	  perror ("fork error");
	  exit (EXIT_FAILURE);
	}
  if (pid == 0)
	{
	  dup2 (fd_read, STDIN_FILENO);
	  close (fd_read);
	  execlp ("cc", "cc", "-O3", "-march=native", "-funroll-loops", "-pipe",
			  "-flto", "-xc", "-Wl,-s", "-Wl,-z,now", "-Wl,--gc-sections", "-",
			  "-Wl,-O3", "-o", name, (char *)NULL);
	  execlp ("gcc", "cc", "-O3", "-march=native", "-funroll-loops", "-pipe",
			  "-flto", "-xc", "-Wl,-s", "-Wl,-z,now", "-Wl,--gc-sections",
			  "-Wl,-O3", "-", "-o", name, (char *)NULL);
	  execlp ("clang", "cc", "-O3", "-march=native", "-funroll-loops", "-pipe",
			  "-flto", "-xc", "-Wl,-s", "-Wl,-z,now", "-Wl,--gc-sections", "-",
			  "-Wl,-O3", "-o", name, (char *)NULL);
	  fprintf (stderr, "\033[1;31mNo working C compiler detected.\033[0m\n");
	  _exit (EXIT_FAILURE);
	}
  else
	{
	  int status;
	  waitpid (pid, &status, 0);
	  if (!WIFEXITED (status) || WEXITSTATUS (status) != 0)
		{
		  fprintf (stderr, "[bfsc] compiler error\n");
		  exit (EXIT_FAILURE);
		}
	}
}

int
main (int argc, char **argv)
{
  char	*filename = NULL;
  char	*outname  = "bfout";
  bool	 strict	  = true;
  bool	 shstrm	  = false;
  bool	 wrap	  = true;
  bool	 heap	  = false;
  size_t stsize	  = 65536;
  size_t optl	  = 0;
  bool	 x		  = false;
  bool	 can	  = false;
  bool	 intr	  = false;
  bool	 turbo	  = false;

  if (argc < 2)
	{
	  phelp ();
	  exit (EXIT_FAILURE);
	}
  for (int i = 1; i < argc; i++)
	{
	  if (strncmp (argv[i], "--no-strict", 11) == 0)
		strict = false;
	  else if (strncmp (argv[i], "--dmp-tok", 9) == 0)
		shstrm = true;
	  else if (strncmp (argv[i], "--no-wrap", 9) == 0)
		wrap = false;
	  else if (strncmp (argv[i], "--allow-canary", 14) == 0)
		can = true;
	  else if (strncmp (argv[i], "--allow-intrinsics", 18) == 0)
		intr = true;
	  else if (strncmp (argv[i], "--heap", 6) == 0)
		heap = true;
	  else if (strncmp (argv[i], "--turbo", 7) == 0)
		turbo = true;
	  else if (strncmp (argv[i], "--x", 3) == 0)
		x = true;
	  else if (strncmp (argv[i], "--stacksize=", 12) == 0)
		{
		  stsize = (size_t)atoll (*(argv + i) + 12);
		  if (!stsize)
			{
			  write (2, "Invalid stacksize\n", 19);
			  return (EXIT_FAILURE);
			}
		}
	  else if (strncmp (argv[i], "--opt-level=", 12) == 0)
		{
		  optl = (size_t)atoll (*(argv + i) + 12);
		  optl = (optl > 0) ? 1 : 0;
		}
	  else if (strncmp (argv[i], "--help", 6) == 0)
		{
		  phelp ();
		  return (0);
		}
	  else if (*argv[i] == '-')
		{
		  fprintf (stderr, "Unknown flag: %s\n\n", argv[i]);
		  phelp ();
		  return (EXIT_FAILURE);
		}
	  else if (!filename)
		filename = argv[i];
	  else
		outname = argv[i];
	}
  if (!filename)
	{
	  fprintf (stderr, "no file to compile\n");
	  return EXIT_FAILURE;
	}
  char *src = read_file (filename, x, can, intr);
  if (!src)
	return EXIT_FAILURE;
  _66v_t_tokenseq_t o = lex (src, strict, shstrm, &stsize);
  if (shstrm)
	{
	  optimize (&o, optl);
	  _66_WRITEMSG ("==OPT==\n");
	  for (size_t i = 0; i < o.size; i++)
		{
		  const t_tokenseq *t = _66v_t_tokenseq_get (&o, i);
		  if (t)
			printf ("op: %c, len: %zu\n", t->op, t->len);
		}
	  _66v_t_tokenseq_free (&o);
	  return (0);
	}
  _66_WRITEMSG ("[bfsc] compiling");
  int fd[2];
  if (pipe (fd) == -1)
	{
	  perror ("pipe");
	  _66v_t_tokenseq_free (&o);
	  return EXIT_FAILURE;
	}
  pid_t pid = fork ();
  if (pid == -1)
	{
	  perror ("fork");
	  _66v_t_tokenseq_free (&o);
	  return EXIT_FAILURE;
	}
  if (pid == 0)
	{
	  close (fd[1]);
	  compile_c (outname, fd[0]);
	  _66v_t_tokenseq_free (&o);
	}
  else
	{
	  close (fd[0]);
	  if (heap)
		emit_heap (&o, stsize, optl, x, fd[1]);
	  else
		emit (&o, wrap, stsize, optl, x, turbo, fd[1]);
	  close (fd[1]);
	  waitpid (pid, NULL, 0);
	}
}
