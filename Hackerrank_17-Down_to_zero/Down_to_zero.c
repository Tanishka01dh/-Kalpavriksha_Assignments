
#include <stdio.h>
#include <limits.h>
#define MAX 1000000

int dp[MAX + 1];

int downToZero(int n) {
    static int done = 0;

    if(done == 0) {
        for(int i = 0; i <= MAX; i++) {
            dp[i] = INT_MAX;
        }
        dp[0] = 0;

        for(int i = 0; i <= MAX; i++) {

            if(i + 1 <= MAX) {         // decreasing by 1
                if(dp[i+1] > dp[i] + 1) {
                    dp[i+1] = dp[i] + 1;
                }
            }
            for(int j = 2; j <= i && i*j <= MAX; j++) {    // Factorisation

                if(dp[i*j] > dp[i] + 1) {
                    dp[i*j] = dp[i] + 1;
                }
            }
        }
        done = 1;
    }
    return dp[n];
}

int main() {

    int q;
    scanf("%d", &q);
    int arr[q];

    for(int i = 0; i < q; i++) {
        scanf("%d", &arr[i]);
    }

    for(int i = 0; i < q; i++) {
        printf("\n%d", downToZero(arr[i]));
    }
    return 0;
}

