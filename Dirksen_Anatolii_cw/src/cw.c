#include "sentence_io.h"
#include "text_io.h"
#include "functions.h"
#include <stdio.h>
#include <wchar.h>
#include <locale.h>
#include <stdlib.h>

int main(){
    setlocale(LC_ALL, "");
    const float V = 5.9;
    const wchar_t* Name = L"Anatoliy";
    const wchar_t* Surname = L"Dirxen";
    wprintf(L"Course work for option %.1f, created by %ls %ls.\n", V, Name, Surname);

    int task_num;
    if (wscanf(L"%d", &task_num) != 1) {
        fprintf(stderr, "Error: Failed to read task number\n");
        return 0;
    }

    wint_t wc;
    while ((wc = getwchar()) != L'\n' && wc != WEOF);
    
    // Очищаем буфер ввода после scanf
    if(task_num == 5){
        print_help();
        return 0;
    }

    text_t* scanned_text = scan_text();
     if (scanned_text == NULL) {
        // fprintf(stderr, "Error: Failed to create scanned_text\n");
        return 0;
    }
    switch (task_num){
        case 0:
            print_text(scanned_text);
            
            break;
        case 1:
            replace_ending(scanned_text);
            print_text(scanned_text);
            break;
        case 2:
            print_sentences_with_second_word(scanned_text);
            break;
        case 3:
            qsort(scanned_text->sentences, scanned_text->sentences_count, sizeof(sentence_t*), cmp_by_len_words);
            print_text(scanned_text);
            break;
        case 4: {
            text_t* filtered_text = sentences_less_10_words(scanned_text);
            if (filtered_text) {
                print_text(filtered_text);
                free_text(filtered_text);
            }
            break;
        }
        
        default:
            fprintf(stderr, "Error: Invalid task number\n");
            break;
        }
    free_text(scanned_text);
    return 0;
}