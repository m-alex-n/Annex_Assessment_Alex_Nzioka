#include <stdio.h>
#include <math.h>

long pthFactor(long n, long p) {
    if (n <= 0 || p <= 0) return 0;
    if (n == 1) {
        printf("Factors of 1: {1}\n");
        return (p == 1) ? 1 : 0;
    }
    
    long sqrt_n = (long)sqrt(n);
    long factors[100000];  // Much smaller, will store first half only
    int count = 0;
    
    // First pass: collect all factors up to sqrt(n)
    for (long i = 1; i <= sqrt_n; i++) {
        if (n % i == 0) {
            factors[count++] = i;
        }
    }
    
    // Display factors in order
    printf("Factors of %ld: {", n);
    
    // Print first half
    for (int i = 0; i < count; i++) {
        printf("%ld", factors[i]);
        if (i < count - 1) {
            printf(", ");
        }
    }
    
    // Print second half (pairs)
    for (int i = count - 1; i >= 0; i--) {
        long paired = n / factors[i];
        if (paired != factors[i]) {
            printf(", %ld", paired);
        }
    }
    printf("}\n");
    
    // Find p-th factor
    long total_factors = 0;
    for (int i = 0; i < count; i++) {
        total_factors++;
        if (total_factors == p) {
            printf("The %ldth factor is: %ld\n", p, factors[i]);
            return factors[i];
        }
        
        long paired = n / factors[i];
        if (paired != factors[i]) {
            total_factors++;
            if (total_factors == p) {
                printf("The %ldth factor is: %ld\n", p, paired);
                return paired;
            }
        }
    }
    
    printf("The %ldth factor does not exist.\n", p);
    return 0;
}

int main() {
    printf("=== Test Case 1 ===\n");
    long n = 10;
    long p = 3;
    long result = pthFactor(n, p);
    printf("pthFactor(%ld, %ld) = %ld\n\n", n, p, result);
    
    printf("=== Test Case 2 ===\n");
    n = 12;
    p = 6;
    result = pthFactor(n, p);
    printf("pthFactor(%ld, %ld) = %ld\n\n", n, p, result);
    
    printf("=== Test Case 3 ===\n");
    n = 16;
    p = 5;
    result = pthFactor(n, p);
    printf("pthFactor(%ld, %ld) = %ld\n\n", n, p, result);
    
    
    return 0;
}



// gcc pth_factor.c -lm -o pth_factor
// ./pth_factor