#include "text_io.h"
#include "sentence_io.h"
#include <wctype.h>
#include <wchar.h>
#include <stdlib.h>
#include <stdio.h>


void free_text(text_t* text) {
    if (!text) return;
    
    if (text->sentences) {
        for (size_t i = 0; i < text->sentences_count; ++i) {
            if (text->sentences[i]) {
                free(text->sentences[i]->str);
                free(text->sentences[i]);
            }
        }
        free(text->sentences);
    }
    free(text);
}


int strcmp_by_lower_wchar(wchar_t* str_a, wchar_t* str_b){
    if(str_a == NULL || str_b == NULL) return 0;

    while(*str_a && *str_b){
        if(towlower(*str_a) != towlower(*str_b)){
            return 0;
        }
        ++str_a;
        ++str_b;
    }
    return (*str_a == L'\0' && *str_b == L'\0');
}


text_t* scan_text(){
    size_t size = TEXT_BUFF;
    sentence_t* one_sentence;
    sentence_t** text = (sentence_t**)malloc(size * sizeof(sentence_t*));
    size_t* text_lens = (size_t*)malloc(size * sizeof(size_t));

    if (text == NULL || text_lens == NULL) {
        free(text);
        free(text_lens);
        return NULL;
    }
    
    size_t local_sentences_count = 0, empty_sentences_count = 0;
    do{
        if(local_sentences_count == size){
            size *= 2;
            
            sentence_t** tmp_text = (sentence_t**)realloc(text, size * sizeof(sentence_t*));
            if (tmp_text == NULL) {
                for(size_t i = 0; i < local_sentences_count; ++i){
                    if (text[i]) {
                        free(text[i]->str);
                        free(text[i]);
                    }
                }
                free(text);
                free(text_lens);
                return NULL;
            }
            text = tmp_text;
            
            size_t* tmp_lens = realloc(text_lens, size * sizeof(size_t));
            if (tmp_lens == NULL) {
                for(size_t i = 0; i < local_sentences_count; ++i){
                    if (text[i]) {
                        free(text[i]->str);
                        free(text[i]);
                    }
                }
                free(text);
                free(text_lens);
                return NULL;
            }
            text_lens = tmp_lens;
        }
        
        one_sentence = scan_sentence();
        if (one_sentence == NULL) {    
            empty_sentences_count++;
            continue;
        }

        if(one_sentence->str == NULL){
            free(one_sentence);
            empty_sentences_count++;
            continue;
        }

        size_t str_len = wcslen(one_sentence->str);
        if(str_len == 0 || one_sentence->str[0] == L'\n'){
            ++empty_sentences_count;
            free(one_sentence->str);
            free(one_sentence);
        } else {
            empty_sentences_count = 0;
            int is_duplicate = 0;
            for(size_t i = 0; i < local_sentences_count; ++i) {
                if(text[i] && text[i]->str){
                    size_t existing_len = wcslen(text[i]->str);
                    if(existing_len == str_len && 
                        strcmp_by_lower_wchar(one_sentence->str, text[i]->str)) {
                        is_duplicate = 1;
                        free(one_sentence->str);
                        free(one_sentence);
                        break;
                    }
                }
            }
            
            if(!is_duplicate){
                text[local_sentences_count] = one_sentence;
                text_lens[local_sentences_count] = str_len;
                ++local_sentences_count;
            }
        }
    } while(empty_sentences_count < 2);
    free(text_lens);

    if(local_sentences_count == 0){
        free(text);
        return NULL;
    }

    text_t* result_text = (text_t*)malloc(sizeof(text_t));
    if(result_text == NULL){
        for(size_t i = 0; i < local_sentences_count; ++i){
            if (text[i]) {
                free(text[i]->str);
                free(text[i]);
            }
        }
        free(text);
        return NULL;
    }
    
    result_text->sentences = text;
    result_text->capacity = size;
    result_text->sentences_count = local_sentences_count;
    
    return result_text;
}