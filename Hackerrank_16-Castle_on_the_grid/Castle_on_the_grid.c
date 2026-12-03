#include<stdio.h>
#include<stdlib.h>

int minimumMoves(int grid_count, char** grid, int startX, int startY, int goalX, int goalY) {
    int n = grid_count;
    int dist[n][n];
    int i, j;
    
     for(i = 0; i < n; i++){
        for(j = 0; j < n; j++){
            dist[i][j] = -1;
        }
    }
    int queueX[n * n];
    int queueY[n * n];
    int front = 0;
    int rear = 0;  
    queueX[rear] = startX;
    queueY[rear] = startY;
    rear++;
    dist[startX][startY] = 0;
    
    int dx[] = {0, 0, 1, -1};
    int dy[] = {1, -1, 0, 0};
    
    while(front < rear){     
        int x = queueX[front];
        int y = queueY[front];
        front++;
        
        if(x == goalX && y == goalY){
            return dist[x][y];
        }
        for(i = 0; i < 4; i++){
            int newX = x + dx[i];
            int newY = y + dy[i];
            
            while(newX >= 0 && newX < n && newY >= 0 && newY < n &&  grid[newX][newY] == '.'){
                
                if(dist[newX][newY] == -1){
                    dist[newX][newY] = dist[x][y] + 1;
                    queueX[rear] = newX;
                    queueY[rear] = newY;
                    rear++;
                }
                newX = newX + dx[i];
                newY = newY + dy[i];
            }
        }
    }
    return -1;
}

int main(){
    int n, i;
    int startX, startY, goalX, goalY;

    scanf("%d", &n);

    char **grid = malloc(n * sizeof(char *));

    for(i = 0; i < n; i++){
        grid[i] = malloc((n + 1) * sizeof(char));
        scanf("%s", grid[i]);
    }

    scanf("%d %d %d %d", &startX, &startY, &goalX, &goalY);

    int result = minimumMoves(n, grid, startX, startY, goalX, goalY);
    printf("%d\n", result);

    for(i = 0; i < n; i++){
        free(grid[i]);
    }
    free(grid);

    return 0;
}

