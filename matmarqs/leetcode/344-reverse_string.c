void reverseString(char* s, int sSize) {
    // sSize = 5 (0,1,2,3,4) => mid = 2.
    // sSize = 6 (0,1,2,3,4,5) => mid = 3.
    int mid = sSize/2;
    for (int i = 0; i < mid; i++) {
        char temp = s[i];
        s[i] = s[sSize-1-i];
        s[sSize-1-i] = temp;
    }
}
