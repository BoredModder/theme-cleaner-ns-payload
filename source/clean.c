#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <libs/fatfs/ff.h>
#include "clean.h"
#include "config.h"

#define PATH_BUF_SZ 1024

/* out = dir + "/" + name; false if it would overflow out_sz. */
static bool join_path(char *out, size_t out_sz, const char *dir, const char *name)
{
    size_t dl = strlen(dir);
    size_t nl = strlen(name);
    if (dl + 1 + nl + 1 > out_sz)
        return false;
    memcpy(out, dir, dl);
    out[dl] = '/';
    memcpy(out + dl + 1, name, nl);
    out[dl + 1 + nl] = '\0';
    return true;
}

static bool is_dot(const char *n)
{
    return n[0] == '.' && (n[1] == '\0' || (n[1] == '.' && n[2] == '\0'));
}

/* Depth-first delete. To avoid invalidating a directory iterator while
 * mutating it, each pass re-opens the directory, deletes its first real
 * entry, and repeats until the directory is empty; then unlinks it. */
static int rm_tree(const char *path, int depth)
{
    if (depth > THEME_CLEANER_MAX_DEPTH)
        return FR_INT_ERR;

    FILINFO fno;
    FRESULT res = f_stat(path, &fno);
    if (res != FR_OK)
        return res;

    if (fno.fattrib & AM_DIR) {
        for (;;) {
            DIR dir;
            res = f_opendir(&dir, path);
            if (res != FR_OK)
                return res;

            /* find first entry that isn't "." or ".." */
            do {
                res = f_readdir(&dir, &fno);
            } while (res == FR_OK && fno.fname[0] != '\0' && is_dot(fno.fname));

            if (res != FR_OK) {
                f_closedir(&dir);
                return res;
            }
            if (fno.fname[0] == '\0') {   /* directory now empty */
                f_closedir(&dir);
                break;
            }

            char child[PATH_BUF_SZ];
            bool ok = join_path(child, sizeof(child), path, fno.fname);
            f_closedir(&dir);
            if (!ok)
                return FR_NOT_ENOUGH_CORE;

            res = rm_tree(child, depth + 1);
            if (res != FR_OK)
                return res;
        }
    }

    return f_unlink(path);
}

bool theme_exists(void)
{
    FILINFO fno;
    return f_stat(THEME_PATH, &fno) == FR_OK;
}

int theme_delete_recursive(void)
{
    return rm_tree(THEME_PATH, 0);
}
