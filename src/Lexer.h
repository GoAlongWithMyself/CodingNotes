#pragma once
#include "Token.h"

#define DEFAULT_TOKEN_COUNT 8196

typedef struct Lexer {
    const char* code;
    TokenVec* tokens;
    int codeLength;
    int currentPos;
} Lexer;

Lexer* CreateLexer(const char* code) {
    Lexer* newLexer = (Lexer*)malloc(sizeof(Lexer));
    newLexer->code = code;
    newLexer->tokens = CreateTokenVec(DEFAULT_TOKEN_COUNT);
    newLexer->codeLength = strlen(code);
    newLexer->currentPos = 0;
    return newLexer;
}

void FreeLexer(Lexer* lexer) {
    FreeTokenVec(lexer->tokens);
    free(lexer);
}

int GetChar(Lexer* lexer) {
    if (lexer->currentPos >= lexer->codeLength) return EOF;
    return lexer->code[lexer->currentPos];
}

int _isNumber(char ch) {
    return 48<=(int)ch && (int)ch<=57;
}

int _isSymbol(char ch) {
    return  (33 <= (int)ch && (int)ch <= 47) ||
            (58 <= (int)ch && (int)ch <= 64) ||
            (91 <= (int)ch && (int)ch <= 96 && ch != '_') ||
            (123 <= (int)ch && (int)ch <= 126);
}

static int _isIdentChar(char ch) {
    unsigned char c = (unsigned char)ch;
    return  (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '_' ||
            c >= 0x80;   // UTF-8 多字节，中文等
}

static bool CanStartSignedNumber(Token* prev) {
    if (!prev) return true;
    switch (prev->type) {
        case INDENT:
        case DEDENT:
        case NEWLINE:
            return true;
        case SYMBOL:
            // 闭括号后是二元位置；用 strcmp 判断，避免误判
            if (strcmp(prev->symbol, ")") == 0 ||
                strcmp(prev->symbol, "]") == 0 ||
                strcmp(prev->symbol, "}") == 0) {
                return false;
            }
            return true;
        default:
            return false;
    }
}

bool EatNumberToken(Lexer* lexer, char* err, size_t errCap) {
    size_t start = lexer->currentPos;
    size_t pos = start;

    // 可选正负号
    if (pos < (size_t)lexer->codeLength &&
        (lexer->code[pos] == '+' || lexer->code[pos] == '-')) {
        pos++;
    }

    // 符号后必须紧跟数字，否则不是数字字面量
    if (pos >= (size_t)lexer->codeLength || !_isNumber(lexer->code[pos])) {
        snprintf(err, errCap, "数字缺少数字部分");
        return false;
    }

    // 整数部分（原逻辑，从 pos 继续）
    while (pos < (size_t)lexer->codeLength && _isNumber(lexer->code[pos])) pos++;

    if (pos < (size_t)lexer->codeLength && lexer->code[pos] == '.') {
        pos++;
        if (pos >= (size_t)lexer->codeLength || !_isNumber(lexer->code[pos])) {
            snprintf(err, errCap, "小数点后缺少数字");
            return false;
        }
        while (pos < (size_t)lexer->codeLength && _isNumber(lexer->code[pos])) pos++;
    }

    if (pos < (size_t)lexer->codeLength &&
        (lexer->code[pos] == 'e' || lexer->code[pos] == 'E')) {
        pos++;
        if (pos < (size_t)lexer->codeLength &&
            (lexer->code[pos] == '+' || lexer->code[pos] == '-')) pos++;
        if (pos >= (size_t)lexer->codeLength || !_isNumber(lexer->code[pos])) {
            snprintf(err, errCap, "指数部分缺少数字");
            return false;
        }
        while (pos < (size_t)lexer->codeLength && _isNumber(lexer->code[pos])) pos++;
    }

    size_t len = pos - start;
    if (len == 0) {
        snprintf(err, errCap, "空数字");
        return false;
    }

    char* text = malloc(len + 1);
    if (!text) {
        snprintf(err, errCap, "内存不足");
        return false;
    }
    memcpy(text, lexer->code + start, len);
    text[len] = '\0';

    errno = 0;
    char* endp = NULL;
    double v = strtod(text, &endp);
    bool ok = (endp == text + len) && (errno != ERANGE);
    free(text);                       // 先检查再释放

    if (!ok) {
        snprintf(err, errCap, "数字格式错误或溢出");
        return false;
    }

    Token* tok = CreateToken(NUMBER);
    if (!tok) {
        snprintf(err, errCap, "内存不足");
        return false;
    }
    tok->origin = lexer->code + start;
    tok->originLength = len;
    tok->str = NULL;
    tok->value = v;

    if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
        FreeToken(tok);
        snprintf(err, errCap, "token 入队失败");
        return false;
    }

    lexer->currentPos = (int)pos;
    return true;
}

bool EatSymbolToken(Lexer* lexer, char* err, size_t errCap) {
    size_t pos = lexer->currentPos;
    size_t len = 1;

    if (pos + 1 < (size_t)lexer->codeLength) {
        char a = lexer->code[pos];
        char b = lexer->code[pos + 1];

        if ((a == '=' && b == '=') ||
            (a == '!' && b == '=') ||
            (a == '>' && b == '=') ||
            (a == '<' && b == '=') ||
            (a == '&' && b == '&') ||
            (a == '|' && b == '|')) {
            len = 2;
        }
    }

    Token* tok = CreateToken(SYMBOL);
    if (!tok) { snprintf(err, errCap, "内存不足"); return false; }

    tok->origin = lexer->code + pos;
    tok->originLength = len;
    tok->str = NULL;

    tok->symbol[0] = lexer->code[pos];
    if (len == 2) {
        tok->symbol[1] = lexer->code[pos + 1];
        tok->symbol[2] = '\0';
    } else {
        tok->symbol[1] = '\0';
    }

    if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
        FreeToken(tok);
        snprintf(err, errCap, "token 入队失败");
        return false;
    }

    lexer->currentPos += (int)len;
    return true;
}

bool EatStringToken(Lexer* lexer, char* err, size_t errCap) {
    size_t start = lexer->currentPos;
    if (start >= (size_t)lexer->codeLength || lexer->code[start] != '"') {
        snprintf(err, errCap, "字符串必须以双引号开头");
        return false;
    }

    size_t pos = start + 1;   // 跳过开引号
    size_t cap = 16, len = 0;
    char* buf = malloc(cap);
    if (!buf) { snprintf(err, errCap, "内存不足"); return false; }

    bool closed = false;
    while (pos < (size_t)lexer->codeLength) {
        char ch = lexer->code[pos];

        if (ch == '"') { pos++; closed = true; break; }

        if (ch == '\n' || ch == '\r') {
            snprintf(err, errCap, "字符串内不允许未转义的换行");
            free(buf);
            return false;
        }

        if (ch == '\\') {
            pos++;
            if (pos >= (size_t)lexer->codeLength) break;   // 末尾 \ 未闭合
            char esc = lexer->code[pos++];
            char out;
            switch (esc) {
                case 'n':  out = '\n'; break;
                case 't':  out = '\t'; break;
                case 'r':  out = '\r'; break;
                case '\\': out = '\\'; break;
                case '"':  out = '"';  break;
                default:
                    snprintf(err, errCap, "未知转义序列: \\%c", esc);
                    free(buf);
                    return false;
            }
            if (len + 1 >= cap) {
                if (cap > SIZE_MAX / 2) { free(buf); snprintf(err, errCap, "字符串过长"); return false; }
                cap *= 2;
                char* nb = realloc(buf, cap);
                if (!nb) { free(buf); snprintf(err, errCap, "内存不足"); return false; }
                buf = nb;
            }
            buf[len++] = out;
        } else {
            if (len + 1 >= cap) {
                if (cap > SIZE_MAX / 2) { free(buf); snprintf(err, errCap, "字符串过长"); return false; }
                cap *= 2;
                char* nb = realloc(buf, cap);
                if (!nb) { free(buf); snprintf(err, errCap, "内存不足"); return false; }
                buf = nb;
            }
            buf[len++] = ch;
            pos++;
        }
    }

    if (!closed) {
        snprintf(err, errCap, "字符串未闭合");
        free(buf);
        return false;
    }
    buf[len] = '\0';

    Token* tok = CreateToken(STRING);
    if (!tok) { free(buf); snprintf(err, errCap, "内存不足"); return false; }

    tok->origin = lexer->code + start;
    tok->originLength = pos - start;   // 含两个引号
    tok->str = buf;                    // 解码后的内容
    tok->value = 0;

    if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
        FreeToken(tok);
        snprintf(err, errCap, "token 入队失败");
        return false;
    }

    lexer->currentPos = (int)pos;
    return true;
}

bool EatIdentToken(Lexer* lexer, char* err, size_t errCap) {
    size_t start = lexer->currentPos;
    size_t pos = start;

    while (pos < (size_t)lexer->codeLength && _isIdentChar(lexer->code[pos])) pos++;

    size_t len = pos - start;
    if (len == 0) {
        snprintf(err, errCap, "无法识别的字符: 0x%02X",
                (unsigned char)lexer->code[start]);
        lexer->currentPos++;   // 必须推进，否则 Scan 死循环
        return false;
    }

    char* id = malloc(len + 1);
    if (!id) { snprintf(err, errCap, "内存不足"); return false; }
    memcpy(id, lexer->code + start, len);
    id[len] = '\0';

    Token* tok = CreateToken(IDENT);
    if (!tok) {
        free(id);
        snprintf(err, errCap, "内存不足");
        return false;
    }
    tok->origin = lexer->code + start;
    tok->originLength = len;
    tok->str = NULL;
    tok->id = id;      // IDENT 拥有 NUL 结尾文本
    tok->value = 0;

    if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
        FreeToken(tok);
        snprintf(err, errCap, "token 入队失败");
        return false;
    }

    lexer->currentPos = (int)pos;
    return true;
}

#define TAB_WIDTH 4
#define MAX_INDENT_LEVEL 256

TokenVec* Scan(const char* code, char* err, size_t errCap) {
    Lexer* lexer = CreateLexer(code);
    if (!lexer) { snprintf(err, errCap, "lexer 创建失败"); return NULL; }

    int indentStack[MAX_INDENT_LEVEL];
    int indentTop = 0;
    indentStack[0] = 0;

    bool atLineStart = true;
    bool lineHasToken = false;   // 本行是否产出过 token

    while (lexer->currentPos < lexer->codeLength) {
        int ch = GetChar(lexer);
        if (ch == EOF) break;

        if (ch == '\r') { lexer->currentPos++; continue; }

        if (ch == '\n') {
            if (lineHasToken) {
                Token* tok = CreateToken(NEWLINE);
                if (!tok) { FreeLexer(lexer); snprintf(err, errCap, "内存不足"); return NULL; }
                tok->origin = lexer->code + lexer->currentPos;
                tok->originLength = 1;
                if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
                    FreeToken(tok); FreeLexer(lexer);
                    snprintf(err, errCap, "token 入队失败"); return NULL;
                }
            }
            lexer->currentPos++;
            atLineStart = true;
            lineHasToken = false;
            continue;
        }

        if (atLineStart) {
            size_t indentStart = lexer->currentPos;
            size_t width = 0;

            while (lexer->currentPos < lexer->codeLength) {
                char c = lexer->code[lexer->currentPos];
                if (c == ' ')      { width += 1;         lexer->currentPos++; }
                else if (c == '\t'){ width += TAB_WIDTH; lexer->currentPos++; }
                else break;
            }

            // 空行 / 文件末尾：不参与缩进，也不发 NEWLINE
            char next = (lexer->currentPos < lexer->codeLength)
                        ? lexer->code[lexer->currentPos] : '\0';
            if (next == '\n' || next == '\r' || next == '\0') {
                atLineStart = true;
                continue;
            }

            if ((int)width > indentStack[indentTop]) {
                if (indentTop + 1 >= MAX_INDENT_LEVEL) {
                    FreeLexer(lexer);
                    snprintf(err, errCap, "缩进层级过深");
                    return NULL;
                }
                indentStack[++indentTop] = (int)width;

                Token* tok = CreateToken(INDENT);
                if (!tok) { FreeLexer(lexer); snprintf(err, errCap, "内存不足"); return NULL; }
                tok->origin = lexer->code + indentStart;
                tok->originLength = 1;
                if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
                    FreeToken(tok); FreeLexer(lexer);
                    snprintf(err, errCap, "token 入队失败"); return NULL;
                }
            }
            else if ((int)width < indentStack[indentTop]) {
                while (indentTop > 0 && (int)width < indentStack[indentTop]) {
                    indentTop--;
                    Token* tok = CreateToken(DEDENT);
                    if (!tok) { FreeLexer(lexer); snprintf(err, errCap, "内存不足"); return NULL; }
                    tok->origin = lexer->code + indentStart;
                    tok->originLength = 1;
                    if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
                        FreeToken(tok); FreeLexer(lexer);
                        snprintf(err, errCap, "token 入队失败"); return NULL;
                    }
                }
                if ((int)width != indentStack[indentTop]) {
                    FreeLexer(lexer);
                    snprintf(err, errCap, "缩进不匹配: 当前 %zu, 期望 %d",
                            width, indentStack[indentTop]);
                    return NULL;
                }
            }

            atLineStart = false;
            continue;
        }

        if (ch == ' ' || ch == '\t') { lexer->currentPos++; continue; }

        bool ok = true;
        if (_isNumber((char)ch)) {
            ok = EatNumberToken(lexer, err, errCap);
        }
        else if (ch == '+' || ch == '-') {
            char next = (lexer->currentPos + 1 < lexer->codeLength)
                        ? lexer->code[lexer->currentPos + 1] : '\0';
            Token* prev = (lexer->tokens->size > 0)
                        ? lexer->tokens->data[lexer->tokens->size - 1] : NULL;

            if (CanStartSignedNumber(prev) && _isNumber(next)) {
                ok = EatNumberToken(lexer, err, errCap);
            } else {
                ok = EatSymbolToken(lexer, err, errCap);
            }
        }
        else if (ch == '"')               ok = EatStringToken(lexer, err, errCap);
        else if (_isSymbol((char)ch))     ok = EatSymbolToken(lexer, err, errCap);
        else                              ok = EatIdentToken(lexer, err, errCap);

        if (!ok) { FreeLexer(lexer); return NULL; }
        lineHasToken = true;
    }

    // 文件末尾：最后一行有内容但没换行，补一个 NEWLINE
    if (lineHasToken) {
        Token* tok = CreateToken(NEWLINE);
        if (!tok) { FreeLexer(lexer); snprintf(err, errCap, "内存不足"); return NULL; }
        tok->origin = lexer->code + lexer->codeLength;
        tok->originLength = 0;
        if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
            FreeToken(tok); FreeLexer(lexer);
            snprintf(err, errCap, "token 入队失败"); return NULL;
        }
    }

    // 弹空缩进栈
    while (indentTop > 0) {
        indentTop--;
        Token* tok = CreateToken(DEDENT);
        if (!tok) { FreeLexer(lexer); snprintf(err, errCap, "内存不足"); return NULL; }
        tok->origin = lexer->code + lexer->codeLength;
        tok->originLength = 0;
        if (PushBackTokenVec(lexer->tokens, tok) != ERROR_SUCCESS) {
            FreeToken(tok); FreeLexer(lexer);
            snprintf(err, errCap, "token 入队失败"); return NULL;
        }
    }

    TokenVec* result = lexer->tokens;
    free(lexer);
    return result;
}