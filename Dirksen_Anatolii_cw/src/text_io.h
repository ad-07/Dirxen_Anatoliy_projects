#pragma once
#include "sentence_io.h"
#include <wchar.h>

#define TEXT_BUFF 32

typedef struct text
{
    sentence_t** sentences;
    size_t sentences_count;
    size_t capacity;
} text_t;

int strcmp_by_lower_wchar(wchar_t* str_a, wchar_t* str_b);
text_t* scan_text();
void free_text(text_t* text);
