#include "csv.h"

#include <string.h>

int csv_split(const char *line,
              char *out,
              size_t out_size,
              char *fields[],
              int max_fields)
{
    size_t length;
    size_t read_pos = 0;
    size_t write_pos = 0;
    int count = 0;

    if (line == NULL || out == NULL || fields == NULL ||
        out_size == 0 || max_fields <= 0) {
        return -1;
    }

    length = strlen(line);

    /* 去掉行尾的 CR/LF；字段内部换行不在本解析器支持范围内。 */
    while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r')) {
        --length;
    }

    /* 跳过文件开头的 UTF-8 BOM。 */
    if (length >= 3 &&
        (unsigned char)line[0] == 0xEF &&
        (unsigned char)line[1] == 0xBB &&
        (unsigned char)line[2] == 0xBF) {
        read_pos = 3;
    }

    if (read_pos >= length) {
        return 0;
    }

    while (1) {
        if (count >= max_fields) {
            return -1;
        }

        fields[count] = out + write_pos;

        if (read_pos < length && line[read_pos] == '"') {
            int closed = 0;
            ++read_pos;

            while (read_pos < length) {
                char ch = line[read_pos++];
                if (ch == '"') {
                    if (read_pos < length && line[read_pos] == '"') {
                        if (write_pos + 1 >= out_size) {
                            return -1;
                        }
                        out[write_pos++] = '"';
                        ++read_pos;
                    } else {
                        closed = 1;
                        break;
                    }
                } else {
                    if (write_pos + 1 >= out_size) {
                        return -1;
                    }
                    out[write_pos++] = ch;
                }
            }

            if (!closed) {
                return -1;
            }
            if (read_pos < length && line[read_pos] != ',') {
                return -1;
            }
        } else {
            while (read_pos < length && line[read_pos] != ',') {
                if (write_pos + 1 >= out_size) {
                    return -1;
                }
                out[write_pos++] = line[read_pos++];
            }
        }

        if (write_pos >= out_size) {
            return -1;
        }
        out[write_pos++] = '\0';
        ++count;

        if (read_pos >= length) {
            break;
        }
        if (line[read_pos] == ',') {
            ++read_pos;
        } else {
            return -1;
        }
    }

    return count;
}

void csv_write_field(FILE *out, const char *text)
{
    const char *p;
    int need_quotes = 0;

    if (out == NULL) {
        return;
    }
    if (text == NULL) {
        text = "";
    }

    for (p = text; *p != '\0'; ++p) {
        if (*p == ',' || *p == '"' || *p == '\r' || *p == '\n') {
            need_quotes = 1;
            break;
        }
    }

    if (!need_quotes) {
        fputs(text, out);
        return;
    }

    fputc('"', out);
    for (p = text; *p != '\0'; ++p) {
        if (*p == '"') {
            fputc('"', out);
        }
        fputc(*p, out);
    }
    fputc('"', out);
}
