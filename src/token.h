#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum TokenType {
    NUMBER,  // 数字
    STRING,  // 字符串
    TAB,     // 缩进
    COLON,   // 冒号
    LPS,     // 左小括号
    RPS,     // 右小括号
    LPM,     // 左中括号
    RPM,     // 右中括号
    EQUAL,   // 等于号
    LTSIGN,  // 小于号
    GTSIGN,  // 大于号

    KEYWORD, // 关键字
    FLAG,    // 标记
    SYMBOL,  // 符号
} TokenType;

typedef struct Token {
    TokenType type;
    const char* name;
} Token;

typedef struct Lexer {
    const char* code;
    int codeLength;
    int currentPos;
} Lexer;

Lexer* CreateLexer(const char* code) {
    Lexer* newLexer = (Lexer*)malloc(sizeof(Lexer));
    newLexer->code = code;
    newLexer->codeLength = strlen(code);
    newLexer->currentPos = 0;
    return newLexer;
}

void FreeLexer(Lexer* lexer) {
    free(lexer);
}

const char GetChar(Lexer* lexer) {
    if (lexer->currentPos >= lexer->codeLength) return EOF;
    return lexer->code[lexer->currentPos];
}

int _isNumber(char ch) {
    return 48<=(int)ch && (int)ch<=57;
}

int _isSymbol(char ch) {
    return  (33<=(int)ch && (int)ch<=47) ||
            (58<=(int)ch && (int)ch<=64) ||
            (91<=(int)ch && (int)ch<=96) ||
            (123<=(int)ch && (int)ch<=126);
}

int _isString(char ch) {
    return  (91<=(int)ch && (int)ch<=96) ||
            (65<=(int)ch && (int)ch<=90);
}

void EatNumberToken(Lexer* lexer, Token* token) {

}

void EatSymbolToken(Lexer* lexer, Token* token) {
    
}

void EatStringToken(Lexer* lexer, Token* token) {
    
}

const Token* Scan(const char* code) {
    Lexer* lexer = CreateLexer(code);
    for (lexer->currentPos = 0;lexer->currentPos < lexer->codeLength; lexer->currentPos++) {
        char ch = GetChar(lexer);
        if (_isSymbol(ch)) ;
        else if (_isNumber(ch)) ;
        else if (_isString(ch)) ;
    }
    FreeLexer(lexer);
}
