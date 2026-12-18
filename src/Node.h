#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <errno.h>
#include <stdint.h>

typedef enum NodeType {
    AST_NUMBER,
    AST_STRING,
    AST_IDENT,
    AST_BLOCK,
    AST_SENTENCE
} NodeType;

typedef struct Node
{
    NodeType type;
} Node;
