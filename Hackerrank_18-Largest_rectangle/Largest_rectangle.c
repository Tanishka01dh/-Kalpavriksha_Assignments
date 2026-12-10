#include<stdio.h>

long largestRectangle(int h_count, int* h) {
    
    int stack[h_count];
    int top = -1;
    long maxarea = 0;

    for(int i = 0; i <= h_count; i++) {
        int curr_h;
        if(i == h_count) {
            curr_h = 0;
        }
        else {
            curr_h = h[i];
        }

        while(top != -1 && h[stack[top]] > curr_h) {
            int height = h[stack[top]];
            top--;
            int width;
            if(top == -1) {
                width = i;
            }
            else {
                width = i - stack[top] - 1;
            }

            long area = (long)height * width;

            if(area > maxarea) {
                maxarea = area;
            }
        }
        if(i < h_count) {
            stack[++top] = i;
        }
    }
    return maxarea;
}

int main() {

    int n;
    scanf("%d", &n);
    int h[n];

    for(int i = 0; i < n; i++) {
        scanf("%d", &h[i]);
    }

    long result = largestRectangle(n, h);
    printf("\n%ld", result);

    return 0;
}

