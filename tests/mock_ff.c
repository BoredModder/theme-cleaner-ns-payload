#include "stub/libs/fatfs/ff.h"
#include "mock_ff.h"
#include <string.h>
#include <stdlib.h>

typedef struct mnode {
    char           name[256];
    int            is_dir;
    int            deleted;
    int            unlink_fails;
    struct mnode  *children[128];
    int            nchild;
} mnode;

static mnode g_root;                 /* the drive root (unnamed) */
const char  *mock_unlink_log[512];
int          mock_unlink_count;

/* Split "sd:/a/b/c" into components ["a","b","c"], skipping the drive
 * prefix and empty segments. Returns the component count. */
static int split_path(const char *path, char parts[][256], int max)
{
    const char *p = path;
    const char *colon = strchr(path, ':');
    if (colon)
        p = colon + 1;               /* skip "sd:" */
    int n = 0;
    while (*p && n < max) {
        while (*p == '/')
            p++;
        if (!*p)
            break;
        int len = 0;
        while (*p && *p != '/' && len < 255)
            parts[n][len++] = *p++;
        parts[n][len] = '\0';
        n++;
    }
    return n;
}

static mnode *child_by_name(mnode *dir, const char *name)
{
    for (int i = 0; i < dir->nchild; i++)
        if (!dir->children[i]->deleted &&
            strcmp(dir->children[i]->name, name) == 0)
            return dir->children[i];
    return NULL;
}

static mnode *find_node(const char *path)
{
    char parts[128][256];
    int n = split_path(path, parts, 128);
    mnode *cur = &g_root;
    for (int i = 0; i < n; i++) {
        cur = child_by_name(cur, parts[i]);
        if (!cur)
            return NULL;
    }
    return cur;
}

static mnode *make_path(const char *path, int leaf_is_dir)
{
    char parts[128][256];
    int n = split_path(path, parts, 128);
    mnode *cur = &g_root;
    for (int i = 0; i < n; i++) {
        mnode *next = child_by_name(cur, parts[i]);
        if (!next) {
            next = calloc(1, sizeof(mnode));
            strncpy(next->name, parts[i], 255);
            next->is_dir = (i == n - 1) ? leaf_is_dir : 1;
            cur->children[cur->nchild++] = next;
        }
        cur = next;
    }
    return cur;
}

void mock_reset(void)
{
    memset(&g_root, 0, sizeof(g_root));
    g_root.is_dir = 1;
    for (int i = 0; i < mock_unlink_count; i++)
        free((void *)mock_unlink_log[i]);
    mock_unlink_count = 0;
}

void mock_mkdir(const char *path)  { make_path(path, 1); }
void mock_mkfile(const char *path) { make_path(path, 0); }

void mock_set_unlink_fail(const char *path)
{
    mnode *n = find_node(path);
    if (n)
        n->unlink_fails = 1;
}

int mock_unlink_index(const char *path)
{
    for (int i = 0; i < mock_unlink_count; i++)
        if (strcmp(mock_unlink_log[i], path) == 0)
            return i;
    return -1;
}

/* ---- FatFS mock surface ---- */

FRESULT f_stat(const TCHAR *path, FILINFO *fno)
{
    mnode *n = find_node(path);
    if (!n)
        return FR_NO_FILE;
    fno->fattrib = n->is_dir ? AM_DIR : 0;
    strncpy(fno->fname, n->name, 255);
    fno->fname[255] = '\0';
    return FR_OK;
}

FRESULT f_opendir(DIR *dp, const TCHAR *path)
{
    mnode *n = find_node(path);
    if (!n || !n->is_dir)
        return FR_NO_PATH;
    dp->node = n;
    dp->idx = 0;
    return FR_OK;
}

FRESULT f_readdir(DIR *dp, FILINFO *fno)
{
    mnode *dir = (mnode *)dp->node;
    while (dp->idx < dir->nchild) {
        mnode *c = dir->children[dp->idx++];
        if (c->deleted)
            continue;
        fno->fattrib = c->is_dir ? AM_DIR : 0;
        strncpy(fno->fname, c->name, 255);
        fno->fname[255] = '\0';
        return FR_OK;
    }
    fno->fname[0] = '\0';            /* end of directory */
    return FR_OK;
}

FRESULT f_closedir(DIR *dp) { (void)dp; return FR_OK; }

FRESULT f_unlink(const TCHAR *path)
{
    mnode *n = find_node(path);
    if (!n)
        return FR_NO_FILE;
    if (n->unlink_fails)
        return FR_DENIED;
    if (n->is_dir) {
        for (int i = 0; i < n->nchild; i++)
            if (!n->children[i]->deleted)
                return FR_DENIED;    /* FatFS refuses non-empty dirs */
    }
    n->deleted = 1;
    char *copy = malloc(strlen(path) + 1);
    strcpy(copy, path);
    mock_unlink_log[mock_unlink_count++] = copy;
    return FR_OK;
}
