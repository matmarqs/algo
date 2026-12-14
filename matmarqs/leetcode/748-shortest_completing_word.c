#include <stdbool.h>

bool isCompletingWord(char *word, int word_len, int count[26]) {
    int word_count[26] = { 0 };
    for (int i = 0; i < word_len; i++) {
        char c = word[i];
        if ('A' <= c && c <= 'Z') {
            c = c - 'A' + 'a';
        }
        if ('a' <= c && c <= 'z') {
            word_count[c - 'a']++;
        }
    }
    for (int i = 0; i < 26; i++) {
        if (word_count[i] < count[i]) {
            return false;
        }
    }
    return true;
}

char* shortestCompletingWord(char* licensePlate, char** words, int wordsSize) {
    int count[26] = { 0 };
    int licensePlate_len = strlen(licensePlate);
    for (int i = 0; i < licensePlate_len; i++) {
        char c = licensePlate[i];
        if ('A' <= c && c <= 'Z') {
            c = c - 'A' + 'a';
        }
        if ('a' <= c && c <= 'z') {
            count[c - 'a']++;
        }
    }

    int shortest = -1;
    int shortest_len = -1;
    for (int i = wordsSize - 1; i >= 0; i--) {
        int word_len = strlen(words[i]);
        if (isCompletingWord(words[i], word_len, count)) {
            if (shortest == -1 || word_len <= shortest_len) {
                shortest = i;
                shortest_len = word_len;
            }
        }
    }

    return words[shortest];
}
