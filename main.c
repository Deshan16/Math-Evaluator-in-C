#include <stdio.h>
#include "Vec/vec.h"
#include "Str/str.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

typedef enum {
    Token_Number,
    Token_Plus,
    Token_Minus,
    Token_Star,
    Token_Slash,
    Token_LParan,
    Token_RParan
} TokenType;

typedef struct {
    TokenType token_type;
    union {
        double value;
    };
} Token;

double to_double(String value);

Vector* tokeniser(String expression) {
    Vector* token_array = malloc(sizeof(Vector));
    *token_array = createVector(Token);
    for (size_t i = 0; i < get_string_length(expression); i++) {
        Token t;
        if (expression[i] == ' ') continue;

        if (expression[i] == '+') t.token_type = Token_Plus;
        else if (expression[i] == '-') t.token_type = Token_Minus;
        else if (expression[i] == '*') t.token_type = Token_Star;
        else if (expression[i] == '/') t.token_type = Token_Slash;
        else if (expression[i] == '(') t.token_type = Token_LParan;
        else if (expression[i] == ')') t.token_type = Token_RParan;

        else if (isdigit(expression[i])) {
            String num = reserve_string(5);
            while (isdigit(expression[i])) {
                append_char_to_string(num, expression[i++]);
            }
            i--;
            t.token_type = Token_Number;
            t.value = to_double(num);
            free_string(num);
        }
        else { continue; }
        appendToVector(token_array, Token, t);
    }

    return token_array;
}

typedef enum {
    AST_Number,
    AST_ADD,
    AST_SUB,
    AST_MULTI,
    AST_DIV
} ASTKind;

typedef struct AST{
    ASTKind kind;
    union {
        double value;
        struct {
            struct AST* left;
            struct AST* right;
        } Binary;
    };
} AST;

typedef struct {
    Vector* tokens;
    size_t current;
} Parser;

Token* peek(Parser* p) {
    if (p->current >= p->tokens->length) return NULL;

    return (Token*)get_(p->tokens, p->current);
}

Token* next(Parser* p) {
    if (p->current >= p->tokens->length) return NULL;

    return (Token*)get_(p->tokens, p->current++);
}

int match(Parser* p, TokenType type) {
    Token* t = peek(p);
    if (t && t->token_type == type) {
        next(p);
        return 1;
    }

    return 0;
}

AST* new_number(double value) {
    AST* node = malloc(sizeof(AST));
    node->kind = AST_Number;
    node->value = value;
    return node;
}

AST* new_binary(ASTKind kind, AST* left, AST* right) {
    AST* node = malloc(sizeof(AST));
    node->kind = kind;
    node->Binary.left = left;
    node->Binary.right = right;
    return node;
}

AST* parser_expression(Parser* p);

AST* parser_factor(Parser* p) {
    Token* t = peek(p);

    if (!t) {
        printf("Unexpected end if input\n");
        exit(1);
    }

    if (match(p, Token_Number)) {
        return new_number(t->value);
    }

    if (match(p, Token_LParan)) {
        AST* exp = parser_expression(p);

        if (!match(p, Token_RParan)) {
            printf("Expected ')'\n");
            exit(1);
        }

        return exp;
    }

    printf("Unexpected token\n");
    exit(1);
}

AST* parser_term(Parser* p) {
    AST* node = parser_factor(p);

    while (1) {
        if (match(p, Token_Star)) {
            AST* right = parser_factor(p);
            node = new_binary(AST_MULTI, node, right);
        } else if (match(p, Token_Slash)) {
            AST* right = parser_factor(p);
            node = new_binary(AST_DIV, node, right);
        } else {
            break;
        }
    }

    return node;
}

AST* parser_expression(Parser* p) {
    AST* node = parser_term(p);

    while (1) {
        if (match(p, Token_Plus)) {
            AST* right = parser_term(p);
            node = new_binary(AST_ADD, node, right);
        } else if (match(p, Token_Minus)) {
            AST* right = parser_term(p);
            node = new_binary(AST_SUB, node, right);
        } else {
            break;
        }
    }

    return node;
}

AST* parser(Vector* tokens) {
    Parser parser;
    parser.tokens = tokens;
    parser.current = 0;

    return parser_expression(&parser);
}

double evaluate(AST* ast) {
    switch (ast->kind) {
        case AST_Number:
            return ast->value;

        case AST_ADD:
            return evaluate(ast->Binary.left) + evaluate(ast->Binary.right);
        case AST_SUB:
            return evaluate(ast->Binary.left) - evaluate(ast->Binary.right);
        case AST_MULTI:
            return evaluate(ast->Binary.left) * evaluate(ast->Binary.right);
        case AST_DIV:
            return evaluate(ast->Binary.left) / evaluate(ast->Binary.right);
    }

    return 0;
}

void free_ast(AST* node) {
    if (!node) return;

    if (node->kind != AST_Number) {
        free_ast(node->Binary.left);
        free_ast(node->Binary.right);
    }

    free(node);
}

double to_double(String value) {
    size_t point_pos = lfind(value, '.');

    if (point_pos == INVALID_POSITION) point_pos = get_string_length(value);

    double result = 0.0;

    for (size_t i = 0; i < point_pos; i++) {
        double digit = (value[i] - '0') * pow(10.0, (double)(point_pos - i -1));
        result += digit;
    }

    for (size_t i = point_pos + 1; i < get_string_length(value); i++) {
        double digit = (value[i] - '0') / pow(10.0, (double)(i - point_pos));
        result += digit;
    }

    return result;
}

int main(void) {
    String expr1 = create_string("(25 + 30) / 2");
    Vector* tokens = tokeniser(expr1);
    AST* root = parser(tokens);

    double result = evaluate(root);

    printf("Result: %f", result);

    free_ast(root);
    destroyVector(tokens);
    free_string(expr1);

    // String x1 = create_string("10075.0083");
    //
    // printf("%f", to_double(x1));
    //
    // free_string(x1);
    return 0;
}

