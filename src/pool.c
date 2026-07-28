/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   pool.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kaaltint                                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/07/16 01:25:52 by kaaltint          #+#    #+#             */
/*   Updated: 2026/07/28 00:00:00 by kaaltint         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "examshell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>

/*
** The exercise pool is data, not code: every exercise lives in its own
** directory holding a subject, a reference implementation, and a small
** "meta.txt" describing it. This file only knows how to find and parse
** those directories -- it carries no knowledge of what any exercise is
** called or what it asks for.
**
** meta.txt is "key=value" per line:
**   level=0            difficulty=1..4      type=program|function
**   files=a.c,b.c       (or *.c for "any file the student names")
**   allowed=<human readable text, must match the subject's own line>
**   syms=<libc symbols the linker may resolve, comma/space separated>
**   given=<headers the exam provides, found in a "given/" subdirectory>
**
** The pool root is $EXAMSHELL_POOL if set, otherwise "<checkout>/demo_pool".
** A directory counts as one exercise the moment it holds both meta.txt and
** ref.c; the scan does not look inside it any further, so given/ and other
** exercise-owned subdirectories are never mistaken for more exercises.
*/

static char	*trim(char *s)
{
	char	*end;

	while (*s == ' ' || *s == '\t')
		s++;
	end = s + strlen(s);
	while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r'))
		*--end = '\0';
	return (s);
}

static void	split_list(char *value, const char *out[MAX_FILES])
{
	char	*save;
	char	*tok;
	int		n;

	n = 0;
	tok = strtok_r(value, ", \t", &save);
	while (tok && n < MAX_FILES - 1)
	{
		out[n++] = es_strdup(tok);
		tok = strtok_r(NULL, ", \t", &save);
	}
	out[n] = NULL;
}

static void	apply_meta_line(t_exercise *ex, char *key, char *val)
{
	if (!strcmp(key, "level"))
		ex->level = atoi(val);
	else if (!strcmp(key, "difficulty"))
		ex->difficulty = atoi(val);
	else if (!strcmp(key, "type"))
		ex->type = !strcmp(val, "function") ? EX_FUNCTION : EX_PROGRAM;
	else if (!strcmp(key, "files"))
		split_list(val, ex->files);
	else if (!strcmp(key, "syms"))
		split_list(val, ex->syms);
	else if (!strcmp(key, "given"))
		split_list(val, ex->given);
	else if (!strcmp(key, "allowed"))
		ex->allowed = es_strdup(val);
}

static int	parse_meta(t_exercise *ex, const char *path)
{
	char	*txt;
	char	*save;
	char	*line;
	char	*eq;

	txt = read_file(path);
	if (!txt)
		return (-1);
	ex->level = 0;
	ex->difficulty = 1;
	ex->type = EX_PROGRAM;
	ex->allowed = NULL;
	ex->files[0] = NULL;
	ex->syms[0] = NULL;
	ex->given[0] = NULL;
	line = strtok_r(txt, "\n", &save);
	while (line)
	{
		eq = strchr(line, '=');
		if (eq)
		{
			*eq = '\0';
			apply_meta_line(ex, trim(line), trim(eq + 1));
		}
		line = strtok_r(NULL, "\n", &save);
	}
	free(txt);
	if (!ex->allowed)
		ex->allowed = es_strdup("");
	return (ex->files[0] ? 0 : -1);
}

char	*pool_root(void)
{
	static char	root[MAX_PATH];
	const char	*env;

	if (root[0])
		return (root);
	env = getenv("EXAMSHELL_POOL");
	if (env && *env)
		snprintf(root, sizeof(root), "%s", env);
	else
		snprintf(root, sizeof(root), "%s/demo_pool", es_root());
	return (root);
}

/*
** Depth-first scan for exercise directories. Recursion stops the moment a
** directory qualifies as one, so an exercise's own given/ or turnin/ content
** is never walked looking for more exercises.
*/
static void	scan(const char *dir, t_exercise *pool, size_t *n)
{
	DIR				*d;
	struct dirent	*e;
	char			meta[MAX_PATH];
	char			ref[MAX_PATH];
	char			child[MAX_PATH];
	struct stat		st;
	const char		*slash;

	snprintf(meta, sizeof(meta), "%s/meta.txt", dir);
	snprintf(ref, sizeof(ref), "%s/ref.c", dir);
	if (path_exists(meta) && path_exists(ref))
	{
		if (*n < MAX_POOL && parse_meta(&pool[*n], meta) == 0)
		{
			slash = strrchr(dir, '/');
			pool[*n].name = es_strdup(slash ? slash + 1 : dir);
			snprintf(pool[*n].dir, sizeof(pool[*n].dir), "%s", dir);
			(*n)++;
		}
		return ;
	}
	d = opendir(dir);
	if (!d)
		return ;
	while ((e = readdir(d)))
	{
		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
			continue ;
		snprintf(child, sizeof(child), "%s/%s", dir, e->d_name);
		if (lstat(child, &st) == 0 && S_ISDIR(st.st_mode))
			scan(child, pool, n);
	}
	closedir(d);
}

static t_exercise	g_pool[MAX_POOL];
static size_t		g_pool_n;
static int			g_pool_loaded;

static void	pool_load(void)
{
	if (g_pool_loaded)
		return ;
	g_pool_loaded = 1;
	g_pool_n = 0;
	scan(pool_root(), g_pool, &g_pool_n);
}

const t_exercise	*pool_all(size_t *count)
{
	pool_load();
	if (count)
		*count = g_pool_n;
	return (g_pool);
}

const t_exercise	*pool_find(const char *name)
{
	size_t				n;
	size_t				i;
	char				path[MAX_PATH];
	const t_exercise	*pool;

	pool = pool_all(&n);
	i = 0;
	while (i < n)
	{
		if (!strcmp(pool[i].name, name))
		{
			snprintf(path, sizeof(path), "%s/ref.c", pool[i].dir);
			if (path_exists(path))
				return (&pool[i]);
			return (NULL);
		}
		i++;
	}
	return (NULL);
}

static int	already_used(const t_exercise *ex, const char **used, size_t used_n)
{
	size_t	i;

	i = 0;
	while (i < used_n)
	{
		if (used[i] && !strcmp(used[i], ex->name))
			return (1);
		i++;
	}
	return (0);
}

/*
** Pick a random unused exercise from `level`, preferring the requested
** difficulty. If that band is empty, keep the level and use the closest band.
** Only exercises that actually have a reference implementation on disk are
** eligible, so a half-populated pool degrades gracefully instead of handing
** out ungradeable questions.
*/
int	pool_pick(int level, int difficulty, const char **used, size_t used_n,
		const t_exercise **out)
{
	const t_exercise	*cand[MAX_POOL];
	size_t				n;
	size_t				i;
	size_t				c;
	int					best;
	int					distance;
	char				path[MAX_PATH];
	const t_exercise	*pool;

	if (difficulty < 1 || difficulty > 4)
		return (-1);
	pool = pool_all(&n);
	c = 0;
	best = 5;
	i = 0;
	while (i < n)
	{
		snprintf(path, sizeof(path), "%s/ref.c", pool[i].dir);
		if (pool[i].level == level && !already_used(&pool[i], used, used_n)
			&& path_exists(path))
		{
			distance = abs(pool[i].difficulty - difficulty);
			if (distance < best)
			{
				best = distance;
				c = 0;
			}
			if (distance == best)
				cand[c++] = &pool[i];
		}
		i++;
	}
	if (c == 0)
		return (-1);
	*out = cand[(size_t)rand() % c];
	return (0);
}

char	*pool_subject(const t_exercise *ex)
{
	char	path[MAX_PATH];

	snprintf(path, sizeof(path), "%s/subject.en.txt", ex->dir);
	return (read_file(path));
}

/* The Turkish rendering of the subject, when one has been written. */
char	*pool_subject_tr(const t_exercise *ex)
{
	char	path[MAX_PATH];

	snprintf(path, sizeof(path), "%s/subject.tr.txt", ex->dir);
	return (read_file(path));
}

char	*pool_examples(const t_exercise *ex)
{
	char	path[MAX_PATH];

	snprintf(path, sizeof(path), "%s/examples.txt", ex->dir);
	return (read_file(path));
}

/*
** Install the headers the exam provides into `dir`. The subjects that come
** with one are explicit that the graded build uses ours, so this is called
** both when handing the question out and again just before compiling.
*/
int	pool_place_given(const t_exercise *ex, const char *dir)
{
	char	src[MAX_PATH];
	char	dst[MAX_PATH];
	int		i;

	i = 0;
	while (ex->given[i])
	{
		snprintf(src, sizeof(src), "%s/given/%s", ex->dir, ex->given[i]);
		snprintf(dst, sizeof(dst), "%s/%s", dir, ex->given[i]);
		if (copy_file(src, dst) != 0)
			return (-1);
		i++;
	}
	return (0);
}
