#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

typedef struct Line {
    char *text;
    struct Line *prev;
    struct Line *next;
} Line;

typedef struct Buffer {
    Line *head;
    Line *tail;
    int num_lines;
} Buffer;

Buffer *buffer_load(char name[]);
void buffer_save(Buffer *buf, char name[]);
void buffer_print(Buffer *buf);
int insert_line(Buffer *buf, int index, const char text[]);
void delete_line(Buffer *buf, int index);
void split_line(Buffer *buf, int index, int col);
void join_line(Buffer *buf, int index);
void help(void);
void quit(Buffer *buf);

Buffer *new_buffer(void);
Line *get_line(Buffer *buf, int index);

int main(void) {
    Buffer *buf = new_buffer();
    if (buf == NULL) {
        return 1;
    }
    char input[2048];
    char cmd[20];
    char args[2048];
    char text[2048];
    int index;
    int col;
    help();
    while (true) {
        printf("> ");
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        args[0] = '\0';
        if (sscanf(input, "%19s %2047[^\n]", cmd, args) < 1) {
            continue;
        }
        for (int i = 0; cmd[i] != '\0'; i++) {
            cmd[i] = (char)tolower((unsigned char)cmd[i]);
        }
        if (strcmp(cmd, "load")==0) {
            Buffer *temp = buffer_load(args);
            if (temp != NULL) {
                quit(buf);
                buf = temp;
            }
        } else if (strcmp(cmd, "save")==0) {
            buffer_save(buf, args);
        } else if (strcmp(cmd, "print")==0) {
            buffer_print(buf);
        } else if (strcmp(cmd, "insert")==0) {
            if (sscanf(args, "%d %2047[^\n]", &index, text) == 2) {
                insert_line(buf, index, text);
            } else {
                printf("please use: INSERT <index> <text>\n");
            }
        } else if (strcmp(cmd, "delete")==0) {
            if (sscanf(args, "%d", &index) == 1) {
                delete_line(buf, index);
            } else {
                printf("please use: DELETE <index>\n");
            }
        } else if (strcmp(cmd, "split")==0) {
            if (sscanf(args, "%d %d", &index, &col) == 2) {
                split_line(buf, index, col);
            } else {
                printf("please use: SPLIT <index> <col>\n");
            }
        } else if (strcmp(cmd, "join")==0) {
            if (sscanf(args, "%d", &index) == 1) {
                join_line(buf, index);
            } else {
                printf("please use format: JOIN <index>\n");
            }
        } else if (strcmp(cmd, "help")==0) {
            help();
        } else if (strcmp(cmd, "quit")==0) {
            break;
        } else {
            printf("not a command, help for help\n");
        }
    }
    quit(buf);
    return 0;
}

Buffer *new_buffer(void) {
    Buffer *buf = malloc(sizeof(Buffer));
    if (buf == NULL) {
        printf("need more memory\n");
        return NULL;
    }
    buf->head = NULL;
    buf->tail = NULL;
    buf->num_lines = 0;
    return buf;
}

Line *get_line(Buffer *buf, int index) {
    Line *now = buf->head;
    int i;
    if (index < 0 || index >= buf->num_lines) {
        printf("line number dosent exist\n");
        return NULL;
    }
    for (i = 0; i < index; i++) {
        now = now->next;
    }
    return now;
}

Buffer *buffer_load(char name[]) {
    FILE *fp = fopen(name, "r");
    if (fp == NULL) {
        printf("wrong file type/name/get a new file\n");
        return NULL;
    }
    Buffer *buf = new_buffer();
    if (buf == NULL) {
        fclose(fp);
        return NULL;
    }
    char row[1024];
    while (fgets(row, sizeof(row), fp) != NULL) {
        row[strcspn(row, "\r\n")] = '\0'; // \0 remover 3000
        if (insert_line(buf, buf->num_lines, row) == 0) {
            quit(buf);
            fclose(fp);
            return NULL;
        }
    }
    fclose(fp);
    return buf;
}

void buffer_save(Buffer *buf, char name[]) {
    FILE *fp = fopen(name, "w");
    if (fp == NULL) {
        printf("file is wrong\n");
        return;
    }
    Line *now = buf->head;
    while (now != NULL) {
        fprintf(fp, "%s\n", now->text);
        now = now->next;
    }
    fclose(fp);
}

void buffer_print(Buffer *buf) {
    Line *now = buf->head;
    int i = 0;
    while (now != NULL) {
        printf("%d: %s\n", i, now->text);
        now = now->next;
        i++;
    }
}

int insert_line(Buffer *buf, int index, const char text[]) {
    Line *temp, *now;
    if (index < 0 || index > buf->num_lines) {
        printf("not a line num\n");
        return 0;
    }
    temp = malloc(sizeof(Line));
    if (temp == NULL) {
        printf("need more memory\n");
        return 0;
    }
    temp->text = malloc(strlen(text) + 1);
    if (temp->text == NULL) {
        free(temp);
        printf("need more memory\n");
        return 0;
    }
    strcpy(temp->text, text);
    if (index == buf->num_lines) {
        temp->prev = buf->tail;
        temp->next = NULL;
        if (buf->tail == NULL) {
            buf->head = temp;
        } else {
            buf->tail->next = temp;
        }
        buf->tail = temp;
    } else {
        now = get_line(buf, index);
        temp->prev = now->prev;
        temp->next = now;
        if (now->prev == NULL) {
            buf->head = temp;
        } else {
            now->prev->next = temp;
        }
        now->prev = temp;
    }
    buf->num_lines++;
    return 1;
}

void delete_line(Buffer *buf, int index) {
    Line *now = get_line(buf, index);
    if (now == NULL) {
        return;
    }
    if (now->prev == NULL) {
        buf->head = now->next;
    } else {
        now->prev->next = now->next;
    }
    if (now->next == NULL) {
        buf->tail = now->prev;
    } else {
        now->next->prev = now->prev;
    }
    free(now->text);
    free(now);
    buf->num_lines--;
}

void split_line(Buffer *buf, int index, int col) {
    Line *now = get_line(buf, index);

    if (now == NULL) {
        return;
    }
    if (col < 0 || col > (int)strlen(now->text)) {
        printf("col dosent exist\n");
        return;
    }
    if (insert_line(buf, index + 1, &now->text[col]) == 1) {
        now->text[col] = '\0';
    }
}

void join_line(Buffer *buf, int index) {
    Line *now = get_line(buf, index);
    if (now == NULL) {
        return;
    }
    if (now->next == NULL) {
        printf("line dont exist\n");
        return;
    }
    char *temp = malloc(strlen(now->text) + strlen(now->next->text) + 1);
    if (temp == NULL) {
        printf("Not enough memory.\n");
        return;
    }
    strcpy(temp, now->text);
    strcat(temp, now->next->text);
    free(now->text);
    now->text = temp;
    delete_line(buf, index + 1);
}

void help(void) {
    printf("LOAD <filename>\nSAVE <filename>\nPRINT\n");
    printf("INSERT <index> <text>\nDELETE <index>\n");
    printf("SPLIT <index> <column>\nJOIN <index>\nHELP\nQUIT\n");
}

void quit(Buffer *buf) {
    Line *now = buf->head;
    while (now != NULL) {
        Line *temp = now->next;
        free(now->text);
        free(now);
        now = temp;
    }
    free(buf);
}