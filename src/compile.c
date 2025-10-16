/* included by main.c */

void create_buffer(struct buffer *ret, uint32_t initial_capacity) {
        memset(ret, 0, sizeof(*ret));
        ret->contents = malloc(initial_capacity);
        ret->capacity = initial_capacity;
}
void destroy_buffer(struct buffer *ret) {
        free(ret->contents);
        memset(ret, 0, sizeof(*ret));
}
void append_bytes_buffer(struct buffer *ret, const uint8_t *bytes, uint32_t length) {
        ret->length += length;
        if(ret->length > ret->capacity) {
                while(ret->length > ret->capacity)
                        ret->capacity <<= 1;
                ret->contents = realloc(ret->contents, ret->capacity);
        }
        memcpy(ret->contents + ret->length - length, bytes, length);
}
void append_string_buffer(struct buffer *ret, const char *string) {
        append_bytes_buffer(ret, (const uint8_t *)string, strlen(string));
}
void append_fstring_buffer(struct buffer *ret, uint32_t max_length, const char *string, ...) {
        char *formatted_string;
        va_list args;

        va_start(args, string);

        formatted_string = malloc(max_length + 1);
        vsnprintf(formatted_string, max_length + 1, string, args);
        append_bytes_buffer(ret, (const uint8_t *)formatted_string, strlen(formatted_string));
        free(formatted_string);

        va_end(args);
}
void write_buffer(struct buffer *ret, const uint8_t *bytes, uint32_t length) {
        ret->length = length;
        if(ret->length > ret->capacity) {
                while(ret->length > ret->capacity)
                        ret->capacity <<= 1;
                ret->contents = realloc(ret->contents, ret->capacity);
        }
        memcpy(ret->contents, bytes, length);
}
void write_bytes_as_string_buffer(struct buffer *ret, const uint8_t *bytes, uint32_t length) {
        write_buffer(ret, bytes, length);
        append_bytes_buffer(ret, (const uint8_t *)"\0", 1);
}

void p_assert(bool condition, uint32_t line, const char *format, ...) {
        va_list args;

        if(!condition) {
                va_start(args, format);

                fprintf(stderr, "\033[1;31mError:\033[m ");
               vfprintf(stderr, format, args);
                fprintf(stderr, " on line %u.\n", line);

                va_end(args);
                exit(1);
        }
}

KEYWORD check_keyword(const char *src, uint32_t *index, uint32_t *place) {
        if(!memcmp("print", src + *place, *index - *place)) return KEYWORD_PRINT;
        if(!memcmp("exit",  src + *place, *index - *place)) return KEYWORD_EXIT;
        else return KEYWORD_NULL;
}

bool expect(EXPECT_TOKEN token, const char *src, uint32_t *index, uint32_t *place, uint32_t line) {
        uint64_t result;
        switch(token) {
        case EXPECT_PUNCTUATOR_COLON:
                if(src[*index] != ':') return false;
                *place  = *index;
                *index += 1;
                return true;

        case EXPECT_OPERATOR_PLUS:
                if(src[*index] != '+') return false;
                *place  = *index;
                *index += 1;
                return true;

        case EXPECT_NUMBER:
                *place = *index;
                if(!(*index += parse_number(&result, src + *place, 0))) {
                        *index = *place;
                        return false;
                }
                return true;

        case EXPECT_STRING:
                if(src[*index] != '\"') return false;
                *place  = *index;
                *index += 1;
                while(src[*index] && src[*index] != '\"') {
                        p_assert(src[*index] > 0x1F, line, "Dissallowed character in string with ASCII: '%u'", src[*index]);
                        if(src[*index] == '\\' && src[*index + 1] == '\"')
                                ++*index;
                        ++*index;
                }
                p_assert(src[*index], line, "String does not end");
                ++*index;
                return true;

        case EXPECT_OR_KEYWORD_IDENTIFIER:
                if(!isalpha(src[*index]) && src[*index] != '_')
                        return false;

                *place = (*index)++;
                while(isalpha(src[*index]) || isdigit(src[*index]) || src[*index] == '_') ++*index;
                return true;

        case EXPECT_KEYWORD_PRINT:
                if(*place == *index && !expect(EXPECT_OR_KEYWORD_IDENTIFIER, src, index, place, line)) return false;
                return check_keyword(src, index, place) == KEYWORD_PRINT;

        case EXPECT_KEYWORD_EXIT:
                if(*place == *index && !expect(EXPECT_OR_KEYWORD_IDENTIFIER, src, index, place, line)) return false;
                return check_keyword(src, index, place) == KEYWORD_EXIT;

        case EXPECT_IDENTIFIER: /* Should be called after all other possible keywords have been exhausted */
                if(*place == *index && !expect(EXPECT_OR_KEYWORD_IDENTIFIER, src, index, place, line)) return false;
                return check_keyword(src, index, place) == KEYWORD_NULL;
        }
}
void skip_spaces(const char *src, uint32_t *place, uint32_t *index, uint32_t *line) {
        while(isspace(src[*index])) {
                if(src[*index] == '\n') ++*line;
                ++*index;
        }
        *place = *index;
}
void skip_comment(const char *src, uint32_t *place, uint32_t *index, uint32_t *line) {
        if(src[*index] != '/' || src[*index + 1] != '*') {
                *place = *index;
                return;
        }
        *index += 2;
        while(src[*index] && src[*index] != '*' && src[*index + 1] != '/') {
                if(src[*index] == '\n') ++*line;
                ++*index;
        }
        p_assert(src[*index], *line, "Comment does not end");
        *index += 2;
        *place  = *index;
}
void skip_nonsequiturs(const char *src, uint32_t *place, uint32_t *index, uint32_t *line) {
        skip_spaces(src, place, index, line);
        skip_comment(src, place, index, line);
}

#define BOILERPLATE_START_FORMAT\
                        "format elf64 executable 3\n"\
                        "entry main\n\n"\
                        "macro strdef name*, [args] {\n"\
                        "common\n"\
                        "    label name\n"\
                        "    dd @f - $ - 4\n"\
                        "forward\n"\
                        "    db args\n"\
                        "common\n"\
                        "    @@:\n"\
                        "}\n"
#define BOILERPLATE_TEXT_FORMAT\
                        "segment readable executable\n"
#define BOILERPLATE_RONLY_FORMAT\
                        "segment readable\n"
#define LABEL_FORMAT    "%.*s:\n"
#define PRINT_FORMAT    "    xor eax, eax\n"\
                        "    inc eax\n"\
                        "    mov edi, eax\n"\
                        "    lea rsi, [%.*s + 4]\n"\
                        "    mov edx, dword [%.*s]\n"\
                        "    syscall\n"
#define EXIT_FORMAT     "    xor edi, edi\n"\
                        "    mov dil, al\n"\
                        "    xor eax, eax\n"\
                        "    mov  al, 0x3C\n"\
                        "    syscall\n"
#define CONST_STRING_FORMAT\
                        "strdef %.*s, %.*s\n"

#define ZERO_EXPR_FORMAT        "    xor %.*s, %.*s\n"
#define EXCHANGE_EXPR_FORMAT    "    mov %.*s, %.*s\n"
#define CONST_EXPR_FORMAT       "    mov %.*s, 0x%016X\n"
#define PLUS_EXPR_FORMAT        "    add eax, ebx\n"

VALUE_TYPE get_constant_type(uint64_t constant) {
        if(constant < 0x100)            return VALUE_BYTE;
        else if(constant < 0x10000)     return VALUE_WORD;
        else if(constant < 0x100000000) return VALUE_DWORD;
        else                            return VALUE_QWORD;
}

void compile_constant(uint64_t constant, struct buffer *text, const char *rb, const char *rw, const char *rd, const char *rq) {
        const char *used_register;
        uint64_t limiter;
        if(!constant) append_string_buffer(text, ZERO_EXPR_FORMAT);
        else {
                switch(get_constant_type(constant)) {
                case VALUE_BYTE:
                        append_fstring_buffer(
                                text,
                                strlen(ZERO_EXPR_FORMAT) + strlen(rd) * 2,
                                ZERO_EXPR_FORMAT,
                                strlen(rd), rd,
                                strlen(rd), rd
                        );
                        used_register = rb;
                        limiter = 0xFF;
                        break;
                case VALUE_WORD:
                        append_fstring_buffer(
                                text,
                                strlen(ZERO_EXPR_FORMAT) + strlen(rd) * 2,
                                ZERO_EXPR_FORMAT,
                                strlen(rd), rd,
                                strlen(rd), rd
                        );
                        used_register = rw;
                        limiter = 0xFFFF;
                        break;
                case VALUE_DWORD: used_register = rd; limiter = 0x00000000FFFFFFFF; break;
                case VALUE_QWORD: used_register = rq; limiter = 0xFFFFFFFFFFFFFFFF; break;
                }
                append_fstring_buffer(
                        text,
                        16 + strlen(used_register) + strlen(CONST_EXPR_FORMAT),
                        CONST_EXPR_FORMAT,
                        strlen(used_register), used_register,
                        constant & limiter
                );
        }
}
void compile_exchange(VALUE_TYPE type, struct buffer *text, const char *rb, const char *rw, const char *rd, const char *rq) {
        printf("HI\n");
        switch(type) {
        case VALUE_BYTE:
        case VALUE_WORD:
        case VALUE_DWORD:
                append_fstring_buffer(
                        text,
                        strlen(rd) + 3 + strlen(EXCHANGE_EXPR_FORMAT),
                        EXCHANGE_EXPR_FORMAT,
                        strlen(rd), rd,
                        3, "eax"
                );
                break;
        case VALUE_QWORD:
                append_fstring_buffer(
                        text,
                        strlen(rq) + 3 + strlen(EXCHANGE_EXPR_FORMAT),
                        EXCHANGE_EXPR_FORMAT,
                        strlen(rq), rq,
                        3, "rax"
                );
                break;
        }
}
uint64_t min(uint64_t a, uint64_t b) {
        return a < b ? a : b;
}
/* returns whether or not the expression compiled was constant */
bool compile_sexpr(struct sexpr *expr, struct buffer *text, struct buffer *ronly, const char *src, uint32_t *place, uint32_t *index, uint32_t *line,
                uint64_t *constant_ret, VALUE_TYPE *type) {
        uint64_t   arg[2];
        bool       arg_constant[2];
        VALUE_TYPE arg_type[2];
        switch(expr->expr_type) {
        case EXPR_PLUS:
                arg_constant[0] = compile_sexpr(expr->children, text, ronly, src, place, index, line, arg, arg_type);
                arg_constant[1] = compile_sexpr(expr->children + 1, text, ronly, src, place, index, line, arg + 1, arg_type + 1);

                if(arg_constant[0] && arg_constant[1]) {
                        *constant_ret = arg[0] + arg[1];
                        return true;
                } else {
                        if(arg_constant[0]) compile_constant(arg[0], text, "bl", "bx", "ebx", "rbx");
                        else                compile_exchange(arg_type[0], text, "bl", "bx", "ebx", "rbx");
                        if(arg_constant[1]) compile_constant(arg[1], text, "al", "ax", "eax", "rax");
                }

                *type = min(arg_type[0], arg_type[1]);
                append_string_buffer(text, PLUS_EXPR_FORMAT);
                return false;
        case EXPR_CONSTANT:
                parse_number(constant_ret, expr->content, strlen(expr->content));
                *type = get_constant_type(*constant_ret);
                return true;
        }
}
bool compile_expression(struct buffer *text, struct buffer *ronly, const char *src, uint32_t *place, uint32_t *index, uint32_t *line) {
        struct sexpr expression;
        uint64_t constant_ret;
        VALUE_TYPE expression_type;
        skip_nonsequiturs(src, place, index, line);
        parse_expression(&expression, src, place, index, line, 0);
        fprintf(stderr, "\033[1;90mDebug:\033[0;90m\n");
        display_sexpr(&expression, 0);
        fprintf(stderr, "\033[m\n");
        
        if(compile_sexpr(&expression, text, ronly, src, place, index, line, &constant_ret, &expression_type))
                compile_constant(constant_ret, text, "al", "ax", "eax", "rax");
        destroy_sexpr(&expression);
}

void compile(struct buffer *ret, const char *src) {
        uint32_t index, lindex, place, line, string_counter;
        uint64_t number;
        char *string_name, *eptr;
        struct buffer text, ronly, string;

        string_name = malloc(10);
        string_counter = 0;
        line  = 1;
        index = 0;
        lindex = -1;
        create_buffer(&text, BUFSIZ);
        create_buffer(&ronly, BUFSIZ);
        create_buffer(&string, BUFSIZ);
        append_string_buffer(&text, BOILERPLATE_TEXT_FORMAT);
        append_string_buffer(&ronly, BOILERPLATE_RONLY_FORMAT);

        while(src[index]) {
                p_assert(lindex != index, line, "Unclassifiable token starting with '%c'", src[index]);
                lindex = index;
                skip_nonsequiturs(src, &place, &index, &line);
                if(!src[index]) break;

                if(!expect(EXPECT_OR_KEYWORD_IDENTIFIER, src, &index, &place, line)) {
                        if(expect(EXPECT_PUNCTUATOR_COLON, src, &index, &place, line)) {
                                skip_nonsequiturs(src, &place, &index, &line);
                                p_assert(expect(EXPECT_IDENTIFIER, src, &index, &place, line), line, "Label (':') expects identifier");
                                append_fstring_buffer(
                                        &text,
                                        index - place + strlen(LABEL_FORMAT),
                                        LABEL_FORMAT,
                                          index - place, src + place
                                );
                        }
                        continue;
                }
                if(expect(EXPECT_KEYWORD_PRINT, src, &index, &place, line)) {
                        skip_nonsequiturs(src, &place, &index, &line);
                        p_assert(expect(EXPECT_STRING, src, &index, &place, line), line, "Print expects string");
                        p_assert(parse_string(&string, src + place, index - place), line, "Invalid string");
                        sprintf(string_name, "S%08X", string_counter);
                        append_fstring_buffer(
                                &text,
                                20 + strlen(PRINT_FORMAT),
                                PRINT_FORMAT,
                                  10, string_name,
                                  10, string_name
                        );
                        append_fstring_buffer(
                                &ronly,
                                index - place + 10 + strlen(CONST_STRING_FORMAT),
                                CONST_STRING_FORMAT,
                                  10, string_name,
                                  string.length, (const char *)string.contents
                        );
                        continue;
                }
                if(expect(EXPECT_KEYWORD_EXIT, src, &index, &place, line)) {
                        skip_nonsequiturs(src, &place, &index, &line);
                        compile_expression(&text, &ronly, src, &place, &index, &line);
                        append_fstring_buffer(
                                &text,
                                strlen(EXIT_FORMAT),
                                EXIT_FORMAT
                        );
                        continue;
                }
        }

        free(string_name);
        append_string_buffer(ret, BOILERPLATE_START_FORMAT);
        append_bytes_buffer(ret, text.contents, text.length);
        append_bytes_buffer(ret, ronly.contents, ronly.length);

        destroy_buffer(&ronly);
        destroy_buffer(&text);
}
