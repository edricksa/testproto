#include <stdio.h>
#include <string.h>
#include "memory_tracker.h"
#include "map.h"

#define MAP_LINE_MAX 1024

int map_load(const char *filename, char ***grid, int *total_rows, int *total_cols)
{
    FILE *map_file;
    char line_buffer[MAP_LINE_MAX];
    char **new_grid;
    int pass_number, row_count, column_count, line_length;
    int row_index, column_index, rows_allocated, error_flag;

    new_grid = NULL;
    row_count = 0;
    column_count = 0;
    row_index = 0;
    rows_allocated = 0;
    error_flag = 0;
    *grid = NULL;
    *total_rows = 0;
    *total_cols = 0;

    map_file = fopen(filename, "r");
    if (map_file == NULL) {
        printf("Error: cannot open map file '%s'.\n", filename);
        return 1;
    }

    /* pass 0 = measure rows/cols, pass 1 = fill the grid */
    for (pass_number = 0; pass_number < 2 && !error_flag; pass_number++) {
        rewind(map_file);
        row_index = 0;

        while (fgets(line_buffer, MAP_LINE_MAX, map_file) != NULL) {
            line_length = (int)strlen(line_buffer);

            /* strip newline; no newline and not at EOF means the line was cut off */
            if (line_length > 0 && line_buffer[line_length - 1] == '\n') {
                line_buffer[--line_length] = '\0';
            } else if (!feof(map_file)) {
                printf("Error: map line too long (max %d chars).\n", MAP_LINE_MAX - 2);
                error_flag = 1;
                break;
            }
            while (line_length > 0 && line_buffer[line_length - 1] == '\r') {
                line_buffer[--line_length] = '\0';
            }

            /* separator: stop reading, everything below is garbage */
            if (strncmp(line_buffer, "===", 3) == 0) {
                break;
            }
            /* blank lines are skipped */
            if (line_length == 0) {
                continue;
            }
            /* comment: '#' followed by a space (or a lone '#') */
            if (line_buffer[0] == '#' && (line_length == 1 || line_buffer[1] == ' ')) {
                continue;
            }

            if (pass_number == 0) {
                row_count++;
                if (line_length > column_count) {
                    column_count = line_length;
                }
            } else {
                for (column_index = 0; column_index < line_length; column_index++) {
                    new_grid[row_index][column_index] = line_buffer[column_index];
                }
                row_index++;
            }
        }

        if (error_flag) {
            break;
        }

        /* between the two passes: allocate the exact-size grid */
        if (pass_number == 0) {
            if (row_count == 0 || column_count == 0) {
                printf("Error: map file '%s' contains no map rows.\n", filename);
                error_flag = 1;
                break;
            }
            new_grid = (char **)MALLOC(row_count * sizeof(char *));
            if (new_grid == NULL) {
                printf("Error: out of memory.\n");
                error_flag = 1;
                break;
            }
            for (rows_allocated = 0; rows_allocated < row_count; rows_allocated++) {
                new_grid[rows_allocated] = (char *)MALLOC(column_count + 1);
                if (new_grid[rows_allocated] == NULL) {
                    printf("Error: out of memory.\n");
                    error_flag = 1;
                    break;
                }
                /* short rows are padded with wall so nobody can walk into the gap */
                memset(new_grid[rows_allocated], '#', column_count);
                new_grid[rows_allocated][column_count] = '\0';
            }
            if (error_flag) {

                break;
            }
        }
    }

    fclose(map_file);

    if (error_flag) {
        if (new_grid != NULL) {
            for (row_index = 0; row_index < rows_allocated; row_index++) {
                FREE(new_grid[row_index]);
            }
            FREE(new_grid);
        }
        return 1;
    }

    *grid = new_grid;
    *total_rows = row_count;
    *total_cols = column_count;
    return 0;
}

void map_free(char **grid, int total_rows)
{
    int row_index;

    if (grid == NULL) {
        return;
    }
    for (row_index = 0; row_index < total_rows; row_index++) {
        FREE(grid[row_index]);
    }
    FREE(grid);
}
