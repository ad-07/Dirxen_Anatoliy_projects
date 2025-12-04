#include "functions.h"
#include <wctype.h>
#include <wchar.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <locale.h>

void print_help(){
    printf("Справка о функциях, числа – номера команды:\n");
    printf("0 - Вывод текста после первичной обязательной обработки\n");
    printf("1 - Изменить все слова в тексте заканчивающиеся на \"ться\"\n"
            "    так чтобы они заканчивались на \"тся\" и наоборот.\n"
            "    Поиск \"ться\" и \"тся\" осуществлять без учёта регистра.\n"
            "    Замену производить на нижний регистр.\n"
            "    Пример: \"ТьсЯ\" -> \"тся\"\n");
    printf("2 - Вывести все предложения, в которых встречается\n"
            "    второе слово первого предложения (без учёта регистра).\n"
            "    Данное слово необходимо выделить зеленым цветом.\n"
            "    Первое предложение выводить не нужно.\n");
    printf("3 - Отсортировать предложения по возрастанию\n"
            "    количества слов в предложении.\n"
            "    В случае равенства сохранить порядок вхождения.\n");
    printf("4 - Удалить все предложения в которых больше 10 слов.\n");
    printf("5 - Вывод этой справки\n");
}

void print_text(text_t* text){
    if(!text || !text->sentences) return;

    size_t limit = text->sentences_count;
    for(size_t i = 0; i<limit; ++i){
        wprintf(L"%ls\n", text->sentences[i]->str);
    }
}


void sentence_to_lower(wchar_t* sentence){
    if (!sentence) return;
    while (*sentence) {
        *sentence = towlower(*sentence);
        sentence++;
    }
}


void replace_ending(text_t* text){
    if(!text || !text->sentences) return;
    size_t limit = text->sentences_count;

    for(size_t i = 0; i<limit; ++i){
        int str_size = wcslen(text->sentences[i]->str);

        wchar_t* lower_sentence = wcsdup(text->sentences[i]->str);
        if(lower_sentence == NULL){
            // fprintf(stderr, "Error: Failed to allocate memory in wcsdup\n");
            return;
        }

        sentence_to_lower(lower_sentence);
        wchar_t punctuation = lower_sentence[str_size-1];
        if(str_size>4 && wcsncmp(lower_sentence + str_size-5, L"ться", 4) == 0){

            wcscpy(text->sentences[i]->str + str_size-5, L"тся");

            text->sentences[i]->str[str_size-2] = punctuation;
            text->sentences[i]->str[str_size-1] = L'\0';
        }
        else if(str_size>3 && wcsncmp(lower_sentence + str_size-4, L"тся", 3) == 0){

            wcscpy(text->sentences[i]->str + str_size-4, L"ться");
            text->sentences[i]->str[str_size] = punctuation;
            text->sentences[i]->str[str_size+1] = L'\0';
        }
        free(lower_sentence);
    }
}

int is_letter(wchar_t wchar){
    if(iswalnum(wchar) || (wchar >= L'А' && wchar <= L'я') || 
        wchar == L'ё' || wchar == L'Ё' || wcschr(L"@\"$#№%^*_-", wchar)){
            return 1;
    }
    return 0;
}


int count_words_in_sentence(wchar_t* sentence){
    if (!sentence) return 0;
    int count_words = 0, i=0;
    int limit = wcslen(sentence);
    while(i<limit && !is_letter(sentence[i])){
        ++i;
    }
    while(i<limit){
        if(!is_letter(sentence[i])){
            ++count_words;
            while(i< limit && !is_letter(sentence[i])){
                ++i;
            }
        }else{
            ++i;
        }
    }
    return count_words;
}


int cmp_by_len_words(const void* a, const void* b){

    const sentence_t* str_a = *(const sentence_t**)a;
    const sentence_t* str_b = *(const sentence_t**)b;

    const int count_words_str_a = count_words_in_sentence(str_a->str);
    const int count_words_str_b = count_words_in_sentence(str_b->str);
    
    if(count_words_str_a > count_words_str_b){
        return 1;
    }else if(count_words_str_a < count_words_str_b){
        return -1;
    }else if(str_a>str_b){
        return 1;
    }else{
        return -1;
    }


}


text_t* sentences_less_10_words(text_t* text){
    if(!text || !text->sentences) return NULL;
    size_t count = 0;
    for(size_t i = 0; i < text->sentences_count; ++i){
        if(count_words_in_sentence(text->sentences[i]->str) < 10){
            count++;
        }
    }
    
    if(count == 0) return NULL;
    
    sentence_t** res_sentences = (sentence_t**)malloc(count * sizeof(sentence_t*));
    if(res_sentences == NULL){
            fprintf(stderr, "Error: Failed to allocate memory in sentences_more_10_words\n");
            return NULL;
        }
    size_t limit = text->sentences_count, count_res_sentences = 0;
    for(size_t i = 0; i<limit; ++i){
        if(count_words_in_sentence(text->sentences[i]->str)<10){

            res_sentences[count_res_sentences] = malloc(sizeof(sentence_t));
            if(res_sentences[count_res_sentences] == NULL){
                fprintf(stderr, "Error: Failed to allocate memory in sentences_more_10_words\n");
                for(size_t j = 0; j < count_res_sentences; ++j) {
                    free(res_sentences[j]->str);
                    free(res_sentences[j]);
                }
                free(res_sentences);
                return NULL;
            }

            size_t len = wcslen(text->sentences[i]->str);
            wchar_t* new_str = malloc((len + 1) * sizeof(wchar_t));
            if(new_str == NULL){
                free(res_sentences[count_res_sentences]);
                for(size_t j = 0; j < count_res_sentences; ++j) {
                    free(res_sentences[j]->str);
                    free(res_sentences[j]);
                }
                free(res_sentences);
                return NULL;
            }

            wcscpy(new_str, text->sentences[i]->str);
            res_sentences[count_res_sentences]->str = new_str;
            res_sentences[count_res_sentences]->capacity = len + 1;
            ++count_res_sentences;
        }
    }
    text_t* result_text = (text_t*)malloc(sizeof(text_t));
    if(result_text == NULL){
        fprintf(stderr, "Error: Failed to allocate memory in sentences_more_10_words\n");
        for(size_t j = 0; j < count_res_sentences; ++j) {
            free(res_sentences[j]->str);
            free(res_sentences[j]);
        }
        free(res_sentences);
        return NULL;
    }
    result_text->sentences = res_sentences;
    result_text->capacity = count;
    result_text->sentences_count = count_res_sentences;
    return result_text;
}



wchar_t* second_word_of_first_sentence(wchar_t* sentence){
    if(!sentence){
        return NULL;
    }
    wchar_t* lower_sentence = wcsdup(sentence);
    if(lower_sentence == NULL){
        fprintf(stderr, "Error: Failed to allocate memory in second_word_of_first_sentence\n");
        return NULL;
    }
    sentence_to_lower(lower_sentence);

    int count_words = 0, i=0, word_id_start = 0, word_id_end = 0;
    int limit = wcslen(lower_sentence);
    while(i<limit && !is_letter(lower_sentence[i])){
        ++i;
    }
    while(i<limit){
        if(!is_letter(lower_sentence[i])){
            ++count_words;
            if(count_words == 2){
                word_id_end = i-1;
                break;
            }
            while(i< limit && !is_letter(lower_sentence[i])){
                ++i;
            }
            if(count_words==1){
                word_id_start = i;
            }
            
        }else{
            ++i;
        }
    }
    int length = word_id_end-word_id_start+1;
    if(length <= 0){
        free(lower_sentence);
        return NULL;
    }
    wchar_t* word = malloc((length+1)*sizeof(wchar_t));
    if(word == NULL){
        fprintf(stderr, "Error: Failed to allocate memory in second_word_of_first_sentence\n");
        free(lower_sentence);
        return NULL;
    }
    wcsncpy(word, lower_sentence+word_id_start, length);
    word[length] = L'\0';
    free(lower_sentence);
    return word;
}



void print_sentences_with_second_word(text_t* text) {
    if (text->sentences_count < 1) {
        fprintf(stderr, "Error: No sentences found\n");
        return;
    }

    // Получаем второе слово первого предложения
    wchar_t* target_word = second_word_of_first_sentence(text->sentences[0]->str);
    if (target_word == NULL) {
        fprintf(stderr, "Error: Failed to get second word from first sentence\n");
        return;
    }
    
    size_t target_len = wcslen(target_word);
    if (target_len == 0) {
        free(target_word);
        return;
    }

    // Проверяем только предложения со второго
    for (size_t i = 1; i < text->sentences_count; ++i) {
        wchar_t* sentence = text->sentences[i]->str;
        wchar_t* lower_sentence = wcsdup(sentence);
        if (lower_sentence == NULL) {
            fprintf(stderr, "Error: Failed to allocate memory\n");
            continue;
        }
        sentence_to_lower(lower_sentence);
        
        wchar_t* position = lower_sentence;
        int has_match = 0;
        
        // Ищем все вхождения целевого слова
        while ((position = wcsstr(position, target_word)) != NULL) {
            // Проверяем, что это целое слово
            int is_word_start = (position == lower_sentence || !is_letter(*(position - 1)));
            int is_word_end = (!*(position + target_len) || !is_letter(*(position + target_len)));
            
            if (is_word_start && is_word_end) {
                has_match = 1;
                break;  // Достаточно одного совпадения
            }
            position += target_len;  // Продолжаем поиск
        }
        
        if (has_match) {
            // Выводим предложение с подсветкой всех вхождений
            wchar_t* orig_position = sentence;
            wchar_t* lower_position = lower_sentence;
            
            while (*lower_position) {
                if (wcsncmp(lower_position, target_word, target_len) == 0) {
                    // Проверяем границы слова
                    int is_word_start = (lower_position == lower_sentence || !is_letter(*(lower_position - 1)));
                    int is_word_end = (!*(lower_position + target_len) || !is_letter(*(lower_position + target_len)));
                    
                    if (is_word_start && is_word_end) {
                        // Выводим часть до слова
                        size_t prefix_len = lower_position - lower_sentence;
                        if (prefix_len > 0) {
                            wchar_t temp = sentence[prefix_len];
                            sentence[prefix_len] = L'\0';
                            wprintf(L"%ls", sentence);
                            sentence[prefix_len] = temp;
                        }
                        
                        // Выводим слово с цветом
                        wprintf(L"\033[32m");
                        for (size_t j = 0; j < target_len; j++) {
                            putwchar(orig_position[j]);
                        }
                        wprintf(L"\033[0m");
                        
                        // Продвигаем указатели
                        orig_position += target_len;
                        lower_position += target_len;
                        sentence += prefix_len + target_len;
                        continue;
                    }
                }
                
                // Если не слово, просто выводим символ и продвигаем указатели
                putwchar(*orig_position);
                orig_position++;
                lower_position++;
                sentence++;
            }
            wprintf(L"\n");
        }
        
        free(lower_sentence);
    }
    
    free(target_word);
}