//
// Created by DELL on 16/02/2026.
//

#ifndef TEST1_VEC_H
#define TEST1_VEC_H

#include <stddef.h>

typedef struct {
    void *data;     /**< Pointer to the data */
    size_t element_size;    /**< Size of one element*/
    size_t length;      /**< Number of characters in the string (excluding null terminator) */
    size_t capacity;    /**< Allocated size of the buffer in bytes */
} Vector;

/**
   * Create a new Vector for specified element type size.
*/
Vector createVector_(size_t elementSize);

void appendToVector_(Vector *vec, void *element);

void *get_(Vector *vec, size_t index);

/**
   * Create a new Vector for specified type.
*/
#define createVector(type) createVector_(sizeof(type));

#define appendToVector(vec, type, value) do { \
    type temp = (value); \
    appendToVector_((vec), &temp); \
} while (0)

#define printVector(vec, type, format) do { \
    printf("{ "); \
    printf(format, *(type*)get_((vec), 0)); \
    for (size_t i = 1; i < (vec)->length; i++) { \
    printf(", "); \
    printf(format, *(type*)get_((vec), i)); \
    } \
    printf(" }\n"); \
} while (0)

#define get(vec, type, i) *(type*)get_((vec), (i))

void popFromVector(Vector *vec);

void clearVector(Vector *vec);

void destroyVector(Vector *vec);

#endif //TEST1_VEC_H