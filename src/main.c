#include <assert.h>
#include <ctype.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "compile.h"
#include "parse.c"
#include "compile.c"

void read_file(char **ret, const char *path) {
        FILE *fp;
        uint32_t length;

        fp = fopen(path, "r");
        if(!fp) {
                fprintf(stderr, "\033[1;31mError:\033[m Cannot open '%s' for reading.\n", path);
                exit(1);
        }

        fseek(fp, 0L, SEEK_END);
        length  = ftell(fp);
        *ret = calloc(1, length + 1);
        fseek(fp, 0L, SEEK_SET);

        fread(*ret, 1, length, fp);
        fclose(fp);
}
void write_file(const struct buffer *src, const char *path) {
        FILE *fp;

        fp = fopen(path, "w");
        if(!fp) {
                fprintf(stderr, "\033[1;31mError:\033[m Cannot open '%s' for writing.\n", path);
                exit(1);
        }

        fwrite(src->contents, 1, src->length, fp);
        fclose(fp);
}

int main(int argc, char **argv) {
        char *src;
        struct buffer output;

        if(argc < 3) {
                fprintf(stderr, "\033[1;33mUsage:\033[m %s <input file> <output file>\n", argv[0]);
                exit(1);
        }

        read_file(&src, argv[1]);
        fprintf(stderr, "\033[1;90mDebug\033[0;90m\n%s\033[m\n", src);

        create_buffer(&output, BUFSIZ);
        compile(&output, src);

        fprintf(stderr, "\033[1;90mDebug\033[0;90n\n%.*s\033[m\n", output.length, output.contents);
        write_file(&output, argv[2]);

        destroy_buffer(&output);
        free(src);
        exit(0);
}
