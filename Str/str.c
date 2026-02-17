//
// Created by DELL on 16/02/2026.
//

#include "str.h"

#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define PAGE_SIZE 4096
#define PAGE_MASK (PAGE_SIZE - 1)

typedef struct {
    size_t capacity;
    size_t length;
    char buffer[];
} String_Header;


// static inline int has_zero(__m128i vec) {
//     __m128i zero_mask = _mm_setzero_si128();
//     return _mm_movemask_epi8(_mm_cmpeq_epi8(vec, zero_mask)) & 0xFF;
// }
//
// static inline int vec_matcher(__m128i vec, unsigned char c) {
//     __m128i match_mask = _mm_set1_epi8((char)c);
//     return _mm_movemask_epi8(_mm_cmpeq_epi8(vec, match_mask)) & 0xFF;
// }

static size_t fast_strlen(const char *str) {
    const char *p = str;

    while ((uintptr_t)p & 7) {
        if (*p == '\0') return (size_t)(p - str);
        p++;
    }

    const __m128i zero_mask = _mm_setzero_si128();

    for (;;) {
        const __m128i chunk = _mm_loadl_epi64((const __m128i*)p);
        const int mask = _mm_movemask_epi8(_mm_cmpeq_epi8(chunk, zero_mask)) & 0xFF;

        if (mask) return (size_t)(p - str) + __builtin_ctz(mask);

        p += 8;
    }
}

static bool is_eql(const char *str1, const char *str2, size_t len) {
    size_t i = 0;

    while (((uintptr_t)(str1 + i) & 7) && i < len) {
        if (str1[i] != str2[i]) return false;
        i++;
    }

    for (; i + 8 <= len; i += 8) {
        __m128i a = _mm_loadl_epi64((const __m128i*)(str1 + i));
        __m128i b = _mm_loadl_epi64((const __m128i*)(str2 + i));

        int mask = _mm_movemask_epi8(_mm_cmpeq_epi8(a, b));

        if ((mask & 0xff) != 0xff) return false;
    }

    while (i < len) {
        if (str1[i] != str2[i]) return false;
        i++;
    }

    return true;
}

void fast_memcpy(void *dist, const void *src, const size_t length) {
    const char *s = src;
    char *d = dist;
    size_t i = 0;

    while (i < length) {
        if (((uintptr_t)(s + i) & PAGE_MASK) <= PAGE_SIZE - 8 && ((uintptr_t)(d + i) & PAGE_MASK) <= PAGE_SIZE - 8) break;
        d[i] = s[i];
        i++;
    }

    while (i + 8 <= length) {
        if (((uintptr_t)(s + i) & PAGE_MASK) > PAGE_SIZE - 8 || ((uintptr_t)(d + i) & PAGE_MASK) > PAGE_SIZE - 8) break;

        const __m128i vec = _mm_loadl_epi64((const __m128i*)(s + i));
        _mm_storel_epi64((__m128i*)(d + i), vec);

        i += 8;
    }

    while (i < length) {
        d[i] = s[i];
        i++;
    }
}

void fast_memmove(void *dest, const void *src, const size_t n) {
    const unsigned char *s = src;
    unsigned char *d = dest;

    if (d == s || n == 0) return;


    if (d < s) {
        size_t i = 0;

        while (i < n) {
            if (((uintptr_t)(s + i) & PAGE_MASK) <= PAGE_SIZE - 8 && ((uintptr_t)(d + i) & PAGE_MASK) <= PAGE_SIZE - 8) break;
            d[i] = s[i];
            i++;
        }

        while (i + 8 <= n) {
            if (((uintptr_t)(s + i) & PAGE_MASK) > PAGE_SIZE - 8 && ((uintptr_t)(d + i) & PAGE_MASK) > PAGE_SIZE - 8) break;

            const __m128i vec = _mm_loadl_epi64((const __m128i_u*)(s + i));
            _mm_storel_epi64((__m128i *)(d + i), vec);

            i += 8;
        }
        while (i < n) {
            d[i] = s[i];
            i++;
        }
    } else {
        size_t i = n;

        while (i > 0) {
            i--;
            if (((uintptr_t)(s + i) & PAGE_MASK) <= PAGE_SIZE - 8 && ((uintptr_t)(d + i) & PAGE_MASK) <= PAGE_SIZE - 8) break;
            d[i] = s[i];
        }

        while (i >= 8) {
            size_t j = i - 8;

            if (((uintptr_t)(s + j) & PAGE_MASK) > PAGE_SIZE - 8 && ((uintptr_t)(d + j) & PAGE_MASK) > PAGE_SIZE - 8) break;

            const __m128i vec = _mm_loadl_epi64((const __m128i_u*)(s + j));
            _mm_storel_epi64((__m128i*)(d + j), vec);

            i = j;
        }
        while (i > 0) {
            i--;
            d[i] = s[i];
        }
    }
}


static inline String_Header *string_header_get(String s) {
    return (String_Header*)(s - offsetof(String_Header, buffer));
}

static inline size_t string_length(String s) {
    return string_header_get(s)->length;
}

static String allocate_string(String s, const size_t add_len) {
    String_Header *header = string_header_get(s);

    if (header->length + add_len <= header->capacity) return s;

    size_t new_cap = header->capacity * 2;
    if (new_cap < header->length + add_len) new_cap += add_len;

    // ReSharper disable once CppDFAMemoryLeak
    header = realloc(header, sizeof(String_Header) + new_cap + 1);
    if (!header) return NULL;

    header->capacity = new_cap;
    // ReSharper disable once CppDFAMemoryLeak
    return header->buffer;
}

String create_string(const char *init) {
    const size_t init_len = init ? fast_strlen(init) : 0;
    // ReSharper disable once CppDFAMemoryLeak
    String_Header *header = malloc(sizeof(String_Header) + init_len + 1);
    if (!header) return NULL;

    header->length = init_len;
    header->capacity = init_len;

    if (init) fast_memcpy(header->buffer, init, init_len);
    header->buffer[init_len] = '\0';

    // ReSharper disable once CppDFAMemoryLeak
    return header->buffer;
}

String reserve_string(size_t cap) {
    // ReSharper disable once CppDFAMemoryLeak
    String_Header *header = malloc(cap);
    if (!header) return NULL;

    header->length = 0;
    header->capacity = cap;

    header->buffer[header->length] = '\0';

    // ReSharper disable once CppDFAMemoryLeak
    return header->buffer;
}

size_t get_string_length(String str) {
    return string_length(str);
}

String copy_string(String str) {
    String_Header *h1 = string_header_get(str);
    // ReSharper disable once CppDFAMemoryLeak
    String_Header *h2 = malloc(sizeof(String_Header) + h1->length + 1);
    if (!h2) return NULL;

    h2->length = h1->length;
    h2->capacity = h1->length + 1;
    fast_memcpy(h2->buffer, h1->buffer, h1->length);
    // ReSharper disable once CppDFAMemoryLeak
    return h2->buffer;
}

String append_char_to_string(String dest, const char c) {
    dest = allocate_string(dest, 1);
    if (!dest) return NULL;

    String_Header *header = string_header_get(dest);
    header->buffer[header->length++] = c;
    header->buffer[header->length] = '\0';

    return header->buffer;
}

String append_cstr_to_string(String dest, const char *src) {
    const size_t src_len = fast_strlen(src);
    dest = allocate_string(dest, src_len);
    if (!dest) return NULL;

    String_Header *header = string_header_get(dest);
    fast_memcpy(header->buffer + header->length, src, src_len);
    header->length += src_len;
    header->buffer[header->length] = '\0';

    return header->buffer;
}

String append_string_to_string(String dest, String src) {
    const size_t src_len = string_length(src);
    dest = allocate_string(dest, src_len);
    if (!dest) return NULL;

    String_Header *header = string_header_get(dest);
    fast_memcpy(header->buffer + header->length, src, src_len);
    header->length += src_len;
    header->buffer[header->length] = '\0';

    return header->buffer;
}

String insert_char_to_string(String dest, const char c, size_t index) {
    dest = allocate_string(dest, 1);
    if (!dest) return NULL;


    String_Header *header = string_header_get(dest);
    header->length++;
    fast_memmove(header->buffer + index + 1, header->buffer + index, header->length - index);
    header->buffer[index] = c;
    header->buffer[header->length] = '\0';

    return header->buffer;

}

String insert_cstr_to_string(String dest, const char *src, size_t index) {
    const size_t src_len = fast_strlen(src);
    dest = allocate_string(dest, src_len);
    if (!dest) return NULL;

    String_Header *header = string_header_get(dest);
    header->length += src_len;
    fast_memmove(header->buffer + index + src_len, header->buffer + index, header->length - index);
    fast_memcpy(header->buffer + index, src, src_len);
    header->buffer[header->length] = '\0';

    return header->buffer;
}

String insert_string_to_string(String dest, String src, size_t index) {
    const size_t src_len = string_length(src);
    dest = allocate_string(dest, src_len);
    if (!dest) return NULL;

    String_Header *header = string_header_get(dest);
    header->length += src_len;
    fast_memmove(header->buffer + index + src_len, header->buffer + index, header->length - index);
    fast_memcpy(header->buffer + index, src, src_len);
    header->buffer[header->length] = '\0';

    return header->buffer;
}

String revers_string(String str) {
    String_Header *header = string_header_get(str);
    size_t len = header->length;
    if (len <= 1) return str;

    char *temp = malloc(len + 1);
    if (!temp) return NULL;

    size_t i = 0, remaining = len;

    while (remaining >= 8) {
        uint64_t chunk;

        fast_memcpy(&chunk, header->buffer + (remaining - 8), 8);
        chunk = __builtin_bswap64(chunk);
        fast_memcpy(temp + i, &chunk, 8);

        i += 8;
        remaining -= 8;
    }

    while (remaining > 0) {
        temp[i++] = header->buffer[--remaining];
    }

    temp[len] = '\0';

    fast_memcpy(header->buffer, temp, len);
    free(temp);
    return header->buffer;
}

String clear_string(String str) {
    String_Header *header = string_header_get(str);
    header->length = 0;
    header->buffer[0] = '\0';
    return header->buffer;
}

String sub_string(String str, size_t start, size_t end) {
    if (start > end) {
        size_t temp = start;
        start = end;
        end = temp;
    }
    if (end > string_length(str)) end = string_length(str);
    if (start > string_length(str)) NULL;

    // ReSharper disable once CppDFAMemoryLeak
    String_Header *header = malloc(sizeof(String_Header) + (end - start) + 1);
    if (!header) return NULL;

    header->length = end - start;
    header->capacity = header->length;
    fast_memcpy(header->buffer, str + start, header->length);
    header->buffer[header->length] = '\0';

    // ReSharper disable once CppDFAMemoryLeak
    return header->buffer;
}

bool is_empty_string(String str) {
    return string_length(str) == 0;
}

bool is_equal_string_cstr(String str, const char *cstr) {
    const size_t cs_len = fast_strlen(cstr);
    if (string_length(str) != cs_len) return false;
    return is_eql(str, cstr, cs_len);
}

bool is_equal_string_string(String str1, String str2) {
    const size_t len1 = string_length(str1);
    if (len1 != string_length(str2)) return false;
    return is_eql(str1, str2, len1);
}

bool start_with(String str, const char *prefix) {
    return is_eql(str, prefix, fast_strlen(prefix));
}

size_t lfind(String str, char c) {
    const char *p = str;

    while ((uintptr_t)p & 7) {
        if (*p == '\0') return INVALID_POSITION;
        if (*p == c) return (size_t)(p - str);
        p++;
    }

    const __m128i look_vec = _mm_set1_epi8(c);
    const __m128i zero_vec = _mm_setzero_si128();

    for (;;) {
        const __m128i chunk = _mm_loadl_epi64((const __m128i*)p);

        const int mask = _mm_movemask_epi8(_mm_cmpeq_epi8(chunk, look_vec)) & 0xFF;
        const int zero = _mm_movemask_epi8(_mm_cmpeq_epi8(chunk, zero_vec)) & 0xFF;

        if (mask) return (size_t)(p - str) + __builtin_ctz(mask);
        if (zero) return INVALID_POSITION;

        p += 8;
    }
}

size_t rfind(String str, char c) {
    const size_t len = string_length(str);
    if (len == 0) return INVALID_POSITION;

    const char *p = str + len - 1;

    while ((uintptr_t)(p + 1) & 7) {
        if (*p == c) return (size_t)(p - str);
        if (p == str) return INVALID_POSITION;
        p--;
    }

    const __m128i look_vec = _mm_set1_epi8(c);

    for (;;) {
        const __m128i chunk = _mm_loadl_epi64((const __m128i*)(p - 7));
        const int mask = _mm_movemask_epi8(_mm_cmpeq_epi8(chunk, look_vec)) & 0xFF;

        if (mask) return (size_t)(p - str - 7) + (31 - __builtin_ctz(mask));

        if (p < str + 8) break;

        p -= 8;
    }

    while (p >= str) {
        if (*p == c) return (size_t)(p - str);
        if (p == str) return INVALID_POSITION;
        p--;
    }

    return INVALID_POSITION;
}

String read_input(String str) {
    clear_string(str);
    char c;
    while ((c = getchar()) != '\n' && c != EOF) append_char_to_string(str, c);
    return str;
}

char pop_char(String str) {
    String_Header *header = string_header_get(str);
    char c = header->buffer[--header->length];
    header->buffer[header->length] = '\0';
    return c;
}

String pop_string(String str, size_t count) {
    String_Header *header = string_header_get(str);
    String sub_str = sub_string(str, header->length - count, header->length);
    header->length -= count;
    header->buffer[header->length] = '\0';
    return sub_str;
}

void free_string(String str) {
    if (!str) return;
    free(string_header_get(str));
}
