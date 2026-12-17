#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "operations.h"

static void print_usage(void)
{
    fputs("Использование:\n"
          "  sed_simplified FILE 's/шаблон/замена/'   заменить все совпадения (ERE)\n"
          "  sed_simplified FILE '/шаблон/d'          удалить строки с совпадением\n",
          stderr);
}

/* Читает файл построчно, результат пишет во временный файл и только при
 успехе подменяет им исходный - так при ошибке оригинал остаётся целым. */
static int process_file(const char *path, const command_t *cmd)
{
    char tmp_path[4096];
    snprintf(tmp_path, sizeof tmp_path, "%s.tmp", path);

    FILE *in = fopen(path, "r");
    if (in == NULL) {
        perror(path);
        return 1;
    }
    FILE *out = fopen(tmp_path, "w");
    if (out == NULL) {
        perror(tmp_path);
        fclose(in);
        return 1;
    }

    int failed = 0;
    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    while ((n = getline(&line, &cap, in)) != -1) {
        size_t len = (size_t)n;
        int has_newline = (len > 0 && line[len - 1] == '\n');
        if (has_newline) {
            len--;
            line[len] = '\0';          // снимаем перевод строки 
        }
        if (process_line(cmd, line, len, has_newline, out) != 0) {
            failed = 1;                // причина уже выведена в stderr 
            break;
        }
    }
    free(line);

    /* ferror нужно проверить до fclose. Ошибка чтения или записи, ошибка fclose
     (она сбрасывает буфер на диск) или неудачный rename - во всех случаях
     оригинал остаётся нетронутым, а временный файл удаляется. */
    failed = failed || ferror(in) || ferror(out);
    fclose(in);
    if (fclose(out) != 0 || failed || rename(tmp_path, path) != 0) {
        fprintf(stderr, "не удалось обработать файл '%s'\n", path);
        remove(tmp_path);
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Ошибка: неверное количество аргументов\n");
        print_usage();
        return 1;
    }

    command_t cmd;
    if (parse_command(argv[2], &cmd) != 0) {
        return 1;                      // причина уже выведена в stderr 
    }

    int status = process_file(argv[1], &cmd);
    free_command(&cmd);
    return status;
}
