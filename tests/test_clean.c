#include "stub/libs/fatfs/ff.h"
#include "mock_ff.h"
#include "../source/config.h"
#include "../source/clean.h"
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s\n", msg); failures++; } \
    else         { printf("ok:   %s\n", msg); } \
} while (0)

static void test_missing_theme_reports_absent(void)
{
    mock_reset();
    CHECK(theme_exists() == false, "theme_exists false when nothing present");
    CHECK(theme_delete_recursive() == FR_NO_FILE,
          "delete of missing theme returns FR_NO_FILE");
}

static void test_full_tree_deleted(void)
{
    mock_reset();
    mock_mkdir(THEME_PATH);
    mock_mkfile(THEME_PATH "/romfs/lyt/theme.szs");
    mock_mkfile(THEME_PATH "/romfs/lang/en.txt");
    mock_mkfile(THEME_PATH "/toc.json");

    CHECK(theme_exists() == true, "theme_exists true when present");
    CHECK(theme_delete_recursive() == FR_OK, "delete returns FR_OK");
    CHECK(theme_exists() == false, "theme gone after delete");
}

static void test_children_deleted_before_parents(void)
{
    mock_reset();
    mock_mkdir(THEME_PATH);
    mock_mkfile(THEME_PATH "/romfs/lyt/theme.szs");

    CHECK(theme_delete_recursive() == FR_OK, "delete returns FR_OK (order test)");

    int leaf   = mock_unlink_index(THEME_PATH "/romfs/lyt/theme.szs");
    int midlyt = mock_unlink_index(THEME_PATH "/romfs/lyt");
    int root   = mock_unlink_index(THEME_PATH);
    CHECK(leaf >= 0 && midlyt >= 0 && root >= 0, "all levels unlinked");
    CHECK(leaf < midlyt, "file unlinked before its dir");
    CHECK(midlyt < root, "subdir unlinked before root");
    CHECK(root == mock_unlink_count - 1, "root unlinked last");
}

static void test_unlink_error_propagates_and_stops(void)
{
    mock_reset();
    mock_mkdir(THEME_PATH);
    mock_mkfile(THEME_PATH "/romfs/locked.bin");
    mock_set_unlink_fail(THEME_PATH "/romfs/locked.bin");

    CHECK(theme_delete_recursive() == FR_DENIED,
          "delete returns the failing code (FR_DENIED)");
    CHECK(mock_unlink_index(THEME_PATH) == -1,
          "root NOT unlinked after a child failed");
}

static void test_recursion_guard_trips(void)
{
    mock_reset();
    char path[8192];
    strcpy(path, THEME_PATH);
    for (int i = 0; i < THEME_CLEANER_MAX_DEPTH + 5; i++)
        strcat(path, "/d");
    mock_mkdir(path);               /* creates the whole deep chain */

    CHECK(theme_delete_recursive() == FR_INT_ERR,
          "recursion guard returns FR_INT_ERR on too-deep tree");
}

int main(void)
{
    test_missing_theme_reports_absent();
    test_full_tree_deleted();
    test_children_deleted_before_parents();
    test_unlink_error_propagates_and_stops();
    test_recursion_guard_trips();
    printf("\n%s (%d failures)\n", failures ? "TESTS FAILED" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
