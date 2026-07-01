#ifndef MOCK_FF_CONTROL_H
#define MOCK_FF_CONTROL_H

/* Reset the in-memory tree and the unlink log. */
void mock_reset(void);

/* Create a directory (and any missing parent dirs) at an absolute path
 * like "sd:/atmosphere/contents/0100000000001000". */
void mock_mkdir(const char *path);

/* Create a file (and any missing parent dirs). */
void mock_mkfile(const char *path);

/* Make f_unlink() fail with FR_DENIED for this exact path (simulates a
 * locked / read-only entry). */
void mock_set_unlink_fail(const char *path);

/* Order log of successful f_unlink() calls, most-recent last. */
extern const char *mock_unlink_log[512];
extern int         mock_unlink_count;

/* Position of `path` in the unlink log, or -1 if it was never unlinked. */
int mock_unlink_index(const char *path);

#endif /* MOCK_FF_CONTROL_H */
