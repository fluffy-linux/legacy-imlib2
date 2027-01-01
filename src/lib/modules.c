#include "common.h"

#include <glob.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file.h"
#include "strutils.h"

/* With GLOB_PATHS (Fluffy's glibc) the matches come from its index */
#ifdef GLOB_PATHS
#define MODULE_GLOB_FLAGS (GLOB_PATHS | GLOB_ONLYDIR | GLOB_NOMAGIC)
#else
#define MODULE_GLOB_FLAGS (GLOB_ONLYDIR | GLOB_NOMAGIC)
#endif

/* The directories that are searched for modules: the environment's, or those
 * given when imlib2 was built (PACKAGE_LIB_DIR).  A directory can have `*' for
 * a component; every directory it matches is searched, so that modules can come
 * from several packages. */
static char   **
_module_paths(const char *env, const char *mdir)
{
    char          **ppaths, **pp;
    const char     *penv;
    char            buf[1024];
    glob_t          dirs = { 0 };

    /* `*' alone in the environment's list is the default */
    penv = getenv(env);
    ppaths = __imlib_StrSplit(penv ? penv : "*", ':');
    if (!ppaths)
        return NULL;

    for (pp = ppaths; *pp; pp++)
    {
        const char     *dir = *pp;

        if (strcmp(dir, "*") == 0)
        {
            snprintf(buf, sizeof(buf), "%s/%s", PACKAGE_LIB_DIR, mdir);
            dir = buf;
        }
        glob(dir, MODULE_GLOB_FLAGS | GLOB_APPEND, NULL, &dirs);
    }
    __imlib_StrSplitFree(ppaths);

    return dirs.gl_pathv;
}

char          **
__imlib_PathToFilters(void)
{
    static char   **ppaths = NULL;

    if (ppaths)
        return ppaths;

    ppaths = _module_paths("IMLIB2_FILTER_PATH", "filters");

    return ppaths;
}

char          **
__imlib_PathToLoaders(void)
{
    static char   **ppaths = NULL;

    if (ppaths)
        return ppaths;

    ppaths = _module_paths("IMLIB2_LOADER_PATH", "loaders");

    return ppaths;
}

static bool
_file_is_module(const char *name)
{
    const char     *ext;

    ext = strrchr(name, '.');
    if (!ext)
        return false;

    if (
#ifdef __CYGWIN__
           strcasecmp(ext, ".dll") != 0 &&
#endif
           strcasecmp(ext, ".so") != 0)
        return false;

    return true;
}

char          **
__imlib_ModulesList(char **ppath, int *num_ret)
{
    char          **pp, **list, **l;
    char            file[1024], *p;
    int             num, i, ntot;

    *num_ret = 0;
    list = NULL;

    if (!ppath)
        goto done;

    ntot = 0;

    for (pp = ppath; *pp; pp++)
    {
        l = __imlib_FileDir(*pp, &num);
        if (!l)
            continue;
        if (num <= 0)
            continue;

        list = realloc(list, (ntot + num) * sizeof(char *));
        if (list)
        {
            for (i = 0; i < num; i++)
            {
                if (!_file_is_module(l[i]))
                    continue;
                snprintf(file, sizeof(file), "%s/%s", *pp, l[i]);
                p = strdup(file);
                if (p)
                    list[ntot++] = p;
            }
        }
        __imlib_FileFreeDirList(l, num);
        if (!list)
            goto done;
    }

    *num_ret = ntot;

  done:
    return list;
}

char           *
__imlib_ModuleFind(char **ppath, const char *name)
{
    int             n;
    char          **pp;
    char            nbuf[4096];

    if (!ppath)
        return NULL;

    for (pp = ppath; *pp; pp++)
    {
        n = snprintf(nbuf, sizeof(nbuf), "%s/%s.so", *pp, name);

        if (n < 0 || n >= (int)sizeof(nbuf) || !__imlib_FileIsFile(nbuf))
            continue;

        return strdup(nbuf);
    }

    return NULL;
}
