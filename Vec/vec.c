//
// Created by DELL on 16/02/2026.
//

#include "vec.h"

#include <string.h>
#include <stdlib.h>

Vector createVector_(size_t elementSize) {
    Vector vec;
    vec.element_size = elementSize;
    vec.length = 0;
    vec.capacity = 4;
    vec.data = calloc(vec.capacity, vec.element_size);
    return vec;
}

void appendToVector_(Vector *vec, void *element) {
    if (vec->length >= vec->capacity) {
        vec->capacity *= 2;
        vec->data = realloc(vec->data, vec->element_size * vec->capacity);
    }
    void *target = (char*)vec->data + (vec->length * vec->element_size);
    memcpy(target, element, vec->element_size);
    vec->length++;
}

void popFromVector(Vector *vec) {
    vec->length--;
    void *temp = (char*)vec->data - (vec->length * vec->element_size);
}

void *get_(Vector *vec, size_t index) {
    if (index >= vec->length) return NULL;
    return (char*)vec->data + (index * vec->element_size);
}

void clearVector(Vector *vec) {
    vec->length = 0;
    void *temp = (char*)vec->data - 0;
}

void destroyVector(Vector *vec) {
    free(vec->data);
    vec->data = NULL;
    vec->length = vec->capacity = vec->element_size = 0;
}