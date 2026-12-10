#ifndef CANARYD_CHECKOUT_H
#define CANARYD_CHECKOUT_H

#include <stddef.h>

/*
 * checkout_create()
 *
 * Extracts the files of `commit` (a 40-char hex SHA) from the git repo at
 * `repo_path` into a fresh temp directory, using `git archive`.
 * The repo itself is only read, never modified.
 *
 * On success: writes the temp dir path into dir_out and returns 0.
 * On failure: returns -1 and leaves nothing behind.
 */
int checkout_create(char *repo_path, char *commit, char *dir_out, size_t dir_size);

/*
 * checkout_destroy()
 *
 * Recursively deletes a directory created by checkout_create().
 * Safe to call on a path that no longer exists.
 */
void checkout_destroy(char *dir);

#endif