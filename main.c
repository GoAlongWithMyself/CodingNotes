#include "src/CodingNotes.h"

static const char* TypeName(TokenType t) {
    switch (t) {
        case NONE:   return "NONE";
        case NUMBER: return "NUMBER";
        case STRING: return "STRING";
        case INDENT: return "INDENT";
        case DEDENT: return "DEDENT";
        case IDENT:  return "IDENT";
        case SYMBOL: return "SYMBOL";
        case NEWLINE:return "NEWLINE";
        default:     return "?";
    }
}

static char* ReadFile(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "无法打开 '%s': %s\n", path, strerror(errno));
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return NULL; }
    rewind(f);

    char* buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }

    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (n != (size_t)sz) { free(buf); return NULL; }
    buf[n] = '\0';
    return buf;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "用法: %s <源文件>\n", argv[0]);
        return 1;
    }

    char* text = ReadFile(argv[1]);
    if (!text) return 1;

    char err[2048] = {0};
    TokenVec* tokens = Scan(text, err, sizeof(err));   // 返回 TokenVec*

    if (!tokens) {
        fprintf(stderr, "词法错误: %s\n", err);
        free(text);
        return 1;
    }

    printf("=== 共 %zu 个 token ===\n", tokens->size);
    for (size_t i = 0; i < tokens->size; i++) {
        Token* t = tokens->data[i];
        printf("[%2zu] %-6s origin=\"%.*s\"",
                i, TypeName(t->type),
                (int)t->originLength, t->type!=NEWLINE?t->origin:"NEWLINE");

        switch (t->type) {
            case NUMBER:
                printf("  value=%g", t->value);
                break;
            case STRING:
                printf("  str=\"%s\"", t->str ? t->str : "(null)");
                break;
            case IDENT:
                printf("  id=\"%s\"", t->id ? t->id : "(null)");
                break;
            case SYMBOL:
                printf("  symbol='%s'(0x%02X)", t->symbol,
                    (unsigned char)t->symbol[0]);
                break;
            case INDENT: printf("  (indent)"); break;
            case DEDENT: printf("  (dedent)"); break;
            case NEWLINE: printf("  (newline)"); break;
            default:
                break;
        }
        printf("\n");
    }

    FreeTokenVec(tokens);   // 先释放 token
    free(text);             // 再释放源缓冲（origin 指向它）
    return 0;
}