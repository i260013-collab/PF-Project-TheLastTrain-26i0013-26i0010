#include "util.h"
#include <cctype>
#include <cstring>
#include <iostream>

using namespace std;

int clampInt(int val, int minVal, int maxVal) {
    if (minVal > maxVal) {
        int originalMin = minVal;
        minVal = maxVal;
        maxVal = originalMin;
    }
    if (val < minVal) {
        return minVal;
    }
    if (val > maxVal) {
        return maxVal;
    }
    return val;
}

void trimWhitespace(char* str) {
    if (str == nullptr || str[0] == '\0') {
        return;
    }

    int start = 0;
    while (str[start] != '\0' && isspace(static_cast<unsigned char>(str[start]))) {
        start++;
    }

    int end = static_cast<int>(strlen(str));
    while (end > start && isspace(static_cast<unsigned char>(str[end - 1]))) {
        end--;
    }

    int index = 0;
    while (start < end) {
        str[index] = str[start];
        index++;
        start++;
    }
    str[index] = '\0';
}

bool stringEquals(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) {
        return false;
    }
    return strcmp(a, b) == 0;
}

void printHeader(const char* title) {
    if (title == nullptr) {
        return;
    }

    cout << "\n========================================\n";
    cout << (title == nullptr ? "" : title) << "\n";
    cout << "========================================\n";
}

void clearScreen() {
    cout << "\033[2J\033[H";
    cout.flush();
}
