/* included by main.c */

bool parse_string(struct buffer *output, const char *string, uint32_t length) {
        uint32_t i;
        uint8_t byte;
        for(i = 0; i < length; i++) {
                if(string[i] != '\\') {
                        append_bytes_buffer(output, (const uint8_t *)(string + i), 1);
                        continue;
                }
                i += 1;
                switch(string[i]) {
                case '\\':
                        append_bytes_buffer(output, (const uint8_t *)"\\", 1);
                        continue;
                case '\"':
                        append_string_buffer(output, "\", 0x22, \"");
                        continue;
                case 'n':
                        append_string_buffer(output, "\", 0x0A, \"");
                        continue;
                case 'r':
                        append_string_buffer(output, "\", 0x0D, \"");
                        continue;
                case 'b':
                        append_string_buffer(output, "\", 0x08, \"");
                        continue;
                case 't':
                        append_string_buffer(output, "\", 0x09, \"");
                        continue;
                case 'f':
                        append_string_buffer(output, "\", 0x0C, \"");
                        continue;
                case 'x':
                        append_string_buffer(output, "\", 0x");
                        append_bytes_buffer(output, (const uint8_t *)(string + i + 1), 2);
                        append_string_buffer(output, ", \"");
                        i += 1; if(string[i] < 0x30 || (string[i] > 0x39 && string[i] < 0x41) || string[i] > 0x46) return false;
                        i += 1; if(string[i] < 0x30 || (string[i] > 0x39 && string[i] < 0x41) || string[i] > 0x46) return false;
                        continue;
                }
        }
        return true;
}
uint32_t parse_number(uint64_t *ret, const char *string, uint32_t length) {
        uint32_t i;
        enum {
                BASE_2,
                BASE_8,
                BASE_10,
                BASE_16
        } base;

        *ret = 0;

        if(!memcmp(string, "$b", 2)) {
                base = BASE_2;
                i = 2;
        } else if(!memcmp(string, "$o", 2)) {
                base = BASE_8;
                i = 2;
        } else if(!memcmp(string, "$", 1)) {
                base = BASE_16;
                i = 1;
        } else {
                base = BASE_10;
                i = 0;
        }

        if(length == 0) {
                for(; string[i]; i++) {
                        switch(base) {
                        case BASE_2:
                                if(string[i] != 0x30 || string[i] != 0x31) return i;
                                *ret <<= 1; *ret |= string[i] - 0x30;
                                break;
                        case BASE_8:
                                if(string[i] < 0x30 || string[i] > 0x37) return i;
                                *ret <<= 3;
                                *ret |= string[i] - 0x30;
                                break;
                        case BASE_10:
                                if(string[i] < 0x30 || string[i] > 0x39) return i;
                                *ret *= 10;
                                *ret += string[i] - 0x30;
                                break;
                        case BASE_16:
                                if(string[i] < 0x30 || (string[i] > 0x39 && string[i] < 0x41) || string[i] > 0x46) return i;
                                *ret <<= 4;
                                if(string[i] > 0x39)
                                        *ret |= string[i] - 0x30;
                                else    *ret |= string[i] - 0x37;
                                break;
                        }
                }
                return i;
        }
        for(; i < length; i++) {
                switch(base) {
                case BASE_2:
                        if(string[i] != 0x30 || string[i] != 0x31) return false;
                        *ret <<= 1;
                        *ret |= string[i] - 0x30;
                        break;
                case BASE_8:
                        if(string[i] < 0x30 || string[i] > 0x37) return false;
                        *ret <<= 3;
                        *ret |= string[i] - 0x30;
                        break;
                case BASE_10:
                        if(string[i] < 0x30 || string[i] > 0x39) return false;
                        *ret *= 10;
                        *ret += string[i] - 0x30;
                        break;
                case BASE_16:
                        if(string[i] < 0x30 || (string[i] > 0x39 && string[i] < 0x41) || string[i] > 0x46) return false;
                        *ret <<= 4;
                        if(string[i] > 0x39)
                                *ret |= string[i] - 0x30;
                        else    *ret |= string[i] - 0x37;
                        break;
                }
        }

        return true;
}

typedef enum {
        SEXPR_ATOM,
        SEXPR_CONS
} SEXPR_TYPE;
typedef enum {
        EXPR_IDENTIFIER,
        EXPR_CONSTANT,
        EXPR_PLUS,
        EXPR__MAX
} EXPR_TYPE;
struct sexpr {
        char *content;
        struct sexpr *children;
        EXPR_TYPE expr_type;
        SEXPR_TYPE type;
};

void destroy_sexpr(struct sexpr *ret) {
        if(ret->type == SEXPR_CONS) {
                destroy_sexpr(ret->children);
                destroy_sexpr(ret->children + 1);
                free(ret->children);
        }
        memset(ret, 0, sizeof(*ret));
}
void display_sexpr(struct sexpr *ret, uint32_t nesting) {
        uint32_t i;
        const char *expr_type_str[EXPR__MAX] = {
                "identifier",
                "constant",
                "plus"
        };
        for(i = 0; i < nesting; i++) fprintf(stderr, "|");
        fprintf(stderr, "> %s (%s)\n", expr_type_str[ret->expr_type], ret->content);
        if(ret->type == SEXPR_CONS) {
                display_sexpr(ret->children, nesting + 1);
                display_sexpr(ret->children + 1, nesting + 1);
        }
}
void parse_expression(struct sexpr *ret, const char *src, uint32_t *place, uint32_t *index, uint32_t *line, uint32_t min_bp) {
        struct sexpr lhs, rhs, *tmpchildren;
        uint32_t lbp, rbp, lplace, lindex, rplace, rindex;
        EXPR_TYPE ret_type;
        
        skip_nonsequiturs(src, place, index, line);
        if(expect(EXPECT_IDENTIFIER, src, index, place, *line)) {
                lhs.type = SEXPR_ATOM;
                lhs.expr_type = EXPR_IDENTIFIER;
                lhs.content = calloc(1, *index - *place + 1);
                memcpy(lhs.content, src + *place, *index - *place);
                lhs.children = NULL;
        } else if(expect(EXPECT_NUMBER, src, index, place, *line)) {
                lhs.type      = SEXPR_ATOM;
                lhs.expr_type = EXPR_CONSTANT;
                lhs.children  = NULL;
                lhs.content   = calloc(1, *index - *place + 1);
                memcpy(lhs.content, src + *place, *index - *place);
        } else p_assert(false, *line, "Invalid expression, left hand side is not atomic.");

        while(true) {
                skip_nonsequiturs(src, place, index, line);
                lplace = *place;
                lindex = *index;
                if(expect(EXPECT_OPERATOR_PLUS, src, index, place, *line)) {
                        lbp = 1;
                        rbp = 2;
                        ret_type = EXPR_PLUS;
                        rplace = *place;
                        rindex = *index;
                } else {
                        *index = lindex;
                        *place = lplace;
                        break;
                }
                if(lbp < min_bp) {
                        *index = lindex;
                        *place = *place;
                        break;
                }

                skip_nonsequiturs(src, place, index, line);
                parse_expression(&rhs, src, index, place, line, rbp);
                
                tmpchildren     = lhs.children;
                lhs.children    = malloc(2 * sizeof(*ret->children));
                lhs.children[0] = lhs;
                lhs.children[1] = rhs;
                lhs.content     = calloc(1, *index - *place + 1);
                lhs.type        = SEXPR_CONS;
                lhs.expr_type   = ret_type;
                memcpy(lhs.content, src + rplace, rindex - rplace);

                lhs.children[0].children = tmpchildren;
        }

        memcpy(ret, &lhs, sizeof(lhs));
}
