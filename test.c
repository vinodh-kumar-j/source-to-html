/* this is multi-line comment */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "myheader.h"

#define MAX_SIZE 100
#define PI 3.14159

// Single line comment
int main()//main function
{
    /* welcome to emertxe */
    int i;
    float num = 1,num1 = 0,num2=0.57;
    int arr0[10];
    char str[] = "Hello World";
    double pi = PI;
    const int SIZE = MAX_SIZE;
    unsigned long big_num = 1234567890UL;
    
    // Variable declarations with different types
    short s = 32767;
    long l = 2147483647L;
    char c = 'A';
    unsigned int ui = 4294967295U;
    
    // Array and pointer examples
    int *ptr = &i;
    int numbers[] = {1, 2, 3, 4, 5};
    char *message = "Test message";
    
    // Struct example
    struct Point {
        int x;
        int y;
    } point = {10, 20};
    
    // Union example
    union Data {
        int i;
        float f;
        char str[20];
    } data;
    
    // Enum example
    enum Color {RED, GREEN, BLUE} color = RED;
    
    // Preprocessor conditional
    #ifdef DEBUG
        printf("Debug mode enabled\n");
    #endif
    
    for(i=0;i<=7;i++) 
    {
        if(i==5)
        {
            printf("break with i value as ----> %d\n",i);
            break;
        }
        printf("%d\n",i);
    }
    
    // Switch statement
    switch(color) {
        case RED:
            printf("Color is red\n");
            break;
        case GREEN:
            printf("Color is green\n");
            break;
        case BLUE:
            printf("Color is blue\n");
            break;
        default:
            printf("Unknown color\n");
    }
    
    // While loop
    int j = 0;
    while(j < 5) {
        printf("j = %d\n", j);
        j++;
    }
    
    // Do-while loop
    int k = 0;
    do {
        printf("k = %d\n", k);
        k++;
    } while(k < 3);
    
    // Function calls with different argument types
    printf("String: %s\n", str);
    printf("Character: %c\n", c);
    printf("Integer: %d\n", i);
    printf("Float: %.2f\n", num2);
    printf("Double: %.5f\n", pi);
    printf("Pointer: %p\n", (void*)ptr);
    printf("Unsigned: %u\n", ui);
    printf("Long: %ld\n", l);
    printf("Short: %hd\n", s);
    
    // Bitwise operations
    int a = 5, b = 3;
    printf("a & b = %d\n", a & b);
    printf("a | b = %d\n", a | b);
    printf("a ^ b = %d\n", a ^ b);
    printf("~a = %d\n", ~a);
    printf("a << 1 = %d\n", a << 1);
    printf("a >> 1 = %d\n", a >> 1);
    
    // Ternary operator
    int max = (a > b) ? a : b;
    printf("Max of %d and %d is %d\n", a, b, max);
    
    // Sizeof operator
    printf("Size of int: %zu\n", sizeof(int));
    printf("Size of float: %zu\n", sizeof(float));
    printf("Size of double: %zu\n", sizeof(double));
    printf("Size of char: %zu\n", sizeof(char));
    
    printf("after loop value of i - %d\n",i);
    ~i;
    
    return 0;
}