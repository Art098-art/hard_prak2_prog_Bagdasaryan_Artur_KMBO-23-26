#include <stdlib.h>
#include <string.h>

#include "operations.h"

#define BAD_FORMAT "неверная команда (s/шаблон/замена/ или /шаблон/d)"

// Печатает причину ошибки, освобождает память команды и возвращает 1
static int parse_error(command_t *cmd, const char *message)
{
    fprintf(stderr, "Ошибка: %s\n", message);
    free(cmd->copy);
    return 1;
}

int parse_command(const char *text, command_t *cmd)
{
    char message[256];        // сюда regerror пишет текст ошибки 
    char *pattern;
    char *slash;

    cmd->copy = strdup(text); // копия нужна, чтобы заменить '/' на '\0' 
    cmd->replacement = NULL;

    if (strncmp(cmd->copy, "s/", 2) == 0) {
        /* s/шаблон/замена/ */
        cmd->type = 's';
        pattern = cmd->copy + 2;
        slash = strchr(pattern, '/');              // конец шаблона 
        if (slash == NULL) {
            return parse_error(cmd, BAD_FORMAT);
        }
        *slash = '\0';
        cmd->replacement = slash + 1;
        slash = strchr(cmd->replacement, '/');     // конец замены 
        if (slash == NULL || slash[1] != '\0') {   // после неё ничего быть не должно 
            return parse_error(cmd, BAD_FORMAT);
        }
        *slash = '\0';
    } else if (cmd->copy[0] == '/') {
        /* /шаблон/d */
        cmd->type = 'd';
        pattern = cmd->copy + 1;
        slash = strchr(pattern, '/');
        if (slash == NULL || strcmp(slash + 1, "d") != 0) {
            return parse_error(cmd, BAD_FORMAT);
        }
        *slash = '\0';
    } else {
        return parse_error(cmd, BAD_FORMAT);
    }

    if (pattern[0] == '\0') {
        return parse_error(cmd, "пустой шаблон поиска");
    }

    int rc = regcomp(&cmd->re, pattern, REG_EXTENDED);
    if (rc != 0) {
        regerror(rc, &cmd->re, message, sizeof message);
        return parse_error(cmd, message);
    }
    return 0;
}

void free_command(command_t *cmd)
{
    regfree(&cmd->re);
    free(cmd->copy);
}

// Печатает причину ошибки regexec и возвращает 1
static int regex_error(const command_t *cmd, int rc)
{
    char message[256];
    regerror(rc, &cmd->re, message, sizeof message);
    fprintf(stderr, "Ошибка выполнения регулярного выражения: %s\n", message);
    return 1;
}

// Записывает строку, заменив все совпадения
static int replace_all(const command_t *cmd, const char *line, size_t len, FILE *out)
{
    regmatch_t m[1];
    size_t pos = 0;           // с какого места исходной строки ищем дальше 
    int after_nonempty = 0;   // предыдущее совпадение было непустым и закончилось в pos 

    for (;;) {
        /* Ищем в суффиксе line + pos. Если он не с начала строки,
         ^ не должен совпадать - для этого REG_NOTBOL. */
        int flags = 0;
        if (pos > 0) {
            flags = REG_NOTBOL;
        }
        int rc = regexec(&cmd->re, line + pos, 1, m, flags);
        if (rc == REG_NOMATCH) {
            break;
        }
        if (rc != 0) {
            return regex_error(cmd, rc);
        }

        // Смещения даны от line + pos переводим их в смещения от начала строки
        size_t start = pos + m[0].rm_so;
        size_t end = pos + m[0].rm_eo;

        fwrite(line + pos, 1, start - pos, out);   // текст до совпадения 

        if (end > start) {
            // Непустое совпадение: пишем замену и продолжаем за ним
            fputs(cmd->replacement, out);
            pos = end;
            after_nonempty = 1;
        } else {
            // Пустое совпадение: заменяем один раз, но не сразу после непустого
            if (!(after_nonempty && start == pos)) {
                fputs(cmd->replacement, out);
            }
            after_nonempty = 0;
            if (start == len) {                    // дошли до конца строки 
                pos = len;
                break;
            }
            fputc(line[start], out);               // копируем следующий байт
            pos = start + 1;                       // идём за следующий байт 
        }
    }

    fwrite(line + pos, 1, len - pos, out);         // остаток строки 
    return 0;
}

int process_line(const command_t *cmd, const char *line, size_t len,
                 int has_newline, FILE *out)
{
    if (cmd->type == 'd') {
        int rc = regexec(&cmd->re, line, 0, NULL, 0);
        if (rc == 0) {
            return 0;                              // строка удалена
        }
        if (rc != REG_NOMATCH) {
            return regex_error(cmd, rc);
        }
        fwrite(line, 1, len, out);                 // нет совпадения - строка остаётся 
    } else if (replace_all(cmd, line, len, out) != 0) {
        return 1;
    }

    if (has_newline) {
        fputc('\n', out);
    }
    return 0;
}
