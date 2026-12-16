#ifndef MAP_H
#define MAP_H

/*
 * map_load: reads a .map file into a freshly allocated char** grid.
 * On success returns 0 and fills *grid, *total_rows, *total_cols.
 * On failure prints an error, returns 1, and leaves nothing allocated.
 */
int map_load(const char *filename, char ***grid, int *total_rows, int *total_cols);

/* map_free: frees every row, then the row-pointer array. */
void map_free(char **grid, int total_rows);

#endif
