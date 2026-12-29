/* The database ?:\EXPLORER\EXPFILES.DAT of installed programs. Not used in this version.
   A record has six lines and ends with a line ";". */
#include "setup.h"

#define EXPLORER_LINE_SIZE 100
#define SMALLER(a, b) ((a) < (b) ? (a) : (b))

static char explorer_directory[] = "?:\\EXPLORER";
static char explorer_file[] = "EXPFILES";

/* Copies all records but that of the product, and appends a new one for it */
void merge_product_record(FILE *old_file, FILE *new_file, char *product, char *field2, char *field3, char *field4,
                                 char *field5, char *field6)
{
    int16_t keep_record;
    char line[EXPLORER_LINE_SIZE];
    int16_t line_number = 0;

    while (old_file != NULL && fgets(line, EXPLORER_LINE_SIZE, old_file) != NULL) {
        switch (line_number) {
        case 0:
            keep_record = 1;
            if (strnicmp(line, product, SMALLER(strlen(line) - 1, strlen(product))) == 0) keep_record = 0;
        }
        if (keep_record) fputs(line, new_file);
        if (line[0] == ';') line_number = 0;
        else line_number++;
    }
    fprintf(new_file, "%s\n", product);
    fprintf(new_file, "%s\n", field2);
    fprintf(new_file, "%s\n", field3);
    fprintf(new_file, "%s\n", field4);
    fprintf(new_file, "%s\n", field5);
    fprintf(new_file, "%s\n", field6);
    fprintf(new_file, ";\n");
}

/* 0 or the number of the step that failed */
int16_t update_explorer_database(char drive, char *product, char *field2, char *field3, char *field4, char *field5, char *field6)
{
    char database_path[MAXPATH], temp_path[MAXPATH], backup_path[MAXPATH];
    FILE *database, *temp;

    explorer_directory[0] = drive + 'A';
    strcpy(database_path, explorer_directory);
    strcat(database_path, "\\");
    strcat(database_path, explorer_file);
    strcat(database_path, ".DAT");
    strcpy(temp_path, explorer_directory);
    strcat(temp_path, "\\");
    strcat(temp_path, explorer_file);
    strcat(temp_path, ".TMP");
    strcpy(backup_path, explorer_directory);
    strcat(backup_path, "\\");
    strcat(backup_path, explorer_file);
    strcat(backup_path, ".OLD");
    mkdir(explorer_directory);
    database = fopen(database_path, "r");
    if ((temp = fopen(temp_path, "w")) == NULL) return -2;
    merge_product_record(database, temp, product, field2, field3, field4, field5, field6);
    if (database != NULL && fclose(database) != 0) return -3;
    if (fclose(temp) != 0) return -4;
    remove(backup_path);
    if (database != NULL && rename(database_path, backup_path) != 0) return -5;
    if (rename(temp_path, database_path) != 0) return rename(backup_path, database_path) != 0 ? -6 : -7;
    return 0;
}
