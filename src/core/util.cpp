#include "util.h"

// Primitive helper utilities, clamping, and screen control

#include <iostream>
#include <cstdlib>
using namespace std;


// Keeps val between minVal and maxVal
int clampInt(int val, int minVal, int maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

// Removes spaces/tabs/newlines from the start and end of str (in place)
void trimWhitespace(char* str) {
    if (str == nullptr) return;

    // find first non-whitespace character
    int start = 0;
    while (str[start] == ' ' || str[start] == '\t' ||
           str[start] == '\n' || str[start] == '\r') {
        start++;
    }

    // find the end of the string
    int end = start;
    while (str[end] != '\0') end++;

    // walk back over trailing whitespace
    while (end > start && (str[end - 1] == ' ' || str[end - 1] == '\t' ||
                           str[end - 1] == '\n' || str[end - 1] == '\r')) {
        end--;
    }

    // shift the trimmed text to the front
    int i = 0;
    while (start < end) {
        str[i] = str[start];
        i++;
        start++;
    }
    str[i] = '\0';
}

// Returns true if both strings are exactly the same
bool stringEquals(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return false;

    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return false;
        i++;
    }
    return a[i] == b[i]; // both must end at the same time
}

// Prints a title with a line of = signs around it
void printHeader(const char* title) {
    if (title == nullptr) {
        title = "";
    }
    std::cout << "\n==============================\n";
    std::cout << "  " << title << "\n";
    std::cout << "==============================\n";
}

// Clears the console screen
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
