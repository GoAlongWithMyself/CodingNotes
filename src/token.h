#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <errno.h>
#include <stdint.h>

// 错误码
#define ERROR_SUCCESS       0x0000
#define ERROR_INVALID_INDEX 0x0001
#define ERROR_EXPAND_FAILED 0x0002

typedef enum TokenType {
    NONE,
    NUMBER,  // 数字
    STRING,  // 字符串
    IDENT,   // 标识符
    INDENT,  // 缩进增加
    DEDENT,  // 缩进减少
    SYMBOL,  // 符号
    NEWLINE, // 逻辑行结束
} TokenType;

typedef struct Token {
    TokenType type;
    const char* origin;   
    size_t originLength;  
    char* str;       
    char* id;     
    double value;
    char symbol[3];
} Token;

Token* CreateToken(TokenType type) {
    Token* t = calloc(1, sizeof(Token));   // 全零初始化
    if (!t) return NULL;
    t->type = type;
    return t;
}

void FreeToken(Token* token) {
    if (!token) return;
    free(token->str);  
    free(token->id); 
    free(token);        
}

typedef struct TokenVec {
    Token** data;
    size_t size;
    size_t capacity;
} TokenVec;

TokenVec* CreateTokenVec(size_t capacity) {
    TokenVec* v = malloc(sizeof(TokenVec));
    if (!v) return NULL;
    v->data = malloc(capacity * sizeof(Token*));
    if (!v->data) { free(v); return NULL; }
    v->size = 0;          // 已用元素数，初始为 0
    v->capacity = capacity;
    return v;
}

int InsertTokenVec(TokenVec* vec, int index, Token* token) {
    if (index < 0 || (size_t)index >= vec->size) return ERROR_INVALID_INDEX;
    vec->data[index] = token;
    return ERROR_SUCCESS;
}

int PushBackTokenVec(TokenVec* vec, Token* token) {
    if (vec->size >= vec->capacity) {
        size_t newCap = vec->capacity ? vec->capacity * 2 : 8;
        if (newCap > SIZE_MAX / sizeof(Token*)) return ERROR_EXPAND_FAILED;
        Token** p = realloc(vec->data, newCap * sizeof(Token*));
        if (!p) return ERROR_EXPAND_FAILED;
        vec->data = p;
        vec->capacity = newCap;
    }
    vec->data[vec->size++] = token;
    return ERROR_SUCCESS;
}

Token* PopTokenVec(TokenVec* vec) {
    if (0 >= vec->size) return NULL;

    Token* res = vec->data[vec->size-1];
    vec->size -= 1;

    return res;
}

int EraseToken(TokenVec* vec, int index) {
    if (index < 0 || (size_t)index >= vec->size) return ERROR_INVALID_INDEX;
    Token* target = vec->data[index];

    for (size_t i = index; i < vec->size-1; i++) {
        vec->data[i] = vec->data[i+1];
    }

    vec->size -= 1;

    FreeToken(target);
    return ERROR_SUCCESS;
}

Token* GetToken(TokenVec* vec, int index) {
    if (index < 0 || (size_t)index >= vec->size) return NULL;
    return (vec->data[index]);
}

int SetToken(TokenVec* vec, int index, Token* token) {
    if (index < 0 || (size_t)index >= vec->size) return ERROR_INVALID_INDEX;

    vec->data[index] = token;

    return ERROR_SUCCESS;
}

void FreeTokenVec(TokenVec* vec) {
    if (!vec) return;
    for (size_t i = 0; i < vec->size; i++)
        FreeToken(vec->data[i]);
    free(vec->data);
    free(vec);
}
