#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <regex.h>
#include <stdio.h>

// Разобранная команда: s/шаблон/замена/ или /шаблон/d 
typedef struct {
    char type;           // 's' - замена, 'd' - удаление        
    regex_t re;          // скомпилированный шаблон             
    char *copy;          // копия текста команды (её надо free) 
    char *replacement;   // текст замены (внутри copy), для 's' 
} command_t;

/* Разбирает команду и компилирует шаблон
 Возвращает 0 при успехе; при ошибке печатает причину в stderr и возвращает 1 */
int parse_command(const char *text, command_t *cmd);

// Освобождает память команды и regex_t (вызывать после успешного parse_command) 
void free_command(command_t *cmd);

/* Обрабатывает одну строку (БЕЗ '\n', оканчивается на '\0') и пишет результат в out
 has_newline - был ли '\n' в исходном файле
 Возвращает 0 при успехе; при ошибке выполнения regexec печатает причину и возвращает 1 */
int process_line(const command_t *cmd, const char *line, size_t len,
                 int has_newline, FILE *out);

#endif
