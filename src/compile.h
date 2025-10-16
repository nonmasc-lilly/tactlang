/* included by main.c */

struct buffer {
        uint8_t *contents;
        uint32_t length, capacity;
};
void create_buffer(struct buffer *ret, uint32_t initial_capacity);
void destroy_buffer(struct buffer *ret);
void append_bytes_buffer(struct buffer *ret, const uint8_t *bytes, uint32_t length);
void append_string_buffer(struct buffer *ret, const char *string);
void append_fstring_buffer(struct buffer *ret, uint32_t max_length, const char *string, ...);
void write_buffer(struct buffer *ret, const uint8_t *bytes, uint32_t length);
void write_bytes_as_string_buffer(struct buffer *ret, const uint8_t *bytes, uint32_t length);

void p_assert(bool condition, uint32_t line, const char *format, ...);

typedef enum {
        KEYWORD_NULL,
        KEYWORD_PRINT,
        KEYWORD_EXIT
} KEYWORD;
KEYWORD check_keyword(const char *src, uint32_t *index, uint32_t *place);

typedef enum {
        EXPECT_OR_KEYWORD_IDENTIFIER,
        EXPECT_PUNCTUATOR_COLON,
        EXPECT_OPERATOR_PLUS,
        EXPECT_KEYWORD_PRINT,
        EXPECT_KEYWORD_EXIT,
        EXPECT_STRING,
        EXPECT_IDENTIFIER,
        EXPECT_NUMBER
} EXPECT_TOKEN;
bool expect(EXPECT_TOKEN token, const char *src, uint32_t *index, uint32_t *place, uint32_t line);
void skip_spaces(const char *src, uint32_t *place, uint32_t *index, uint32_t *line);
void skip_comment(const char *src, uint32_t *place, uint32_t *index, uint32_t *line);
void skip_nonsequiturs(const char *src, uint32_t *place, uint32_t *index, uint32_t *line);

typedef enum {
        VALUE_BYTE,
        VALUE_WORD,
        VALUE_DWORD,
        VALUE_QWORD,
        VALUE_PTR
} VALUE_TYPE;
bool compile_expression(struct buffer *ret, struct buffer *ronly, const char *src, uint32_t *place, uint32_t *index, uint32_t *line);
void compile(struct buffer *ret, const char *src);
