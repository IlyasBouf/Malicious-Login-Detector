#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
    #define CLEAR_CMD "cls"
#else
    #define CLEAR_CMD "clear"
#endif

#define MAX_LOGS 1000
#define MAX_USERS 100
#define BLACKLIST_SIZE 12
#define THRESHOLD 3

/* --- DATA STRUCTURES --- */

typedef struct {
    char timestamp[20];
    char username[50];
    char status[20];
    char ip[20];
} LoginAttempt;

typedef struct {
    char username[50];
    char last_ip[20];
    int total_fails;
    int current_streak;
    int max_streak;     // Max consecutive failures record
    int is_blacklisted;
} UserStats;

/* MODULE 1: LINKED LIST */
typedef struct ListNode {
    LoginAttempt data;
    struct ListNode* next;
} ListNode;

typedef struct {
    LoginAttempt data[MAX_LOGS];
    int count;
} ArrayStorage;

/* MODULE 2: STACK */
typedef struct StackNode {
    LoginAttempt data;
    struct StackNode* next;
} StackNode;

/* MODULE 3: QUEUE */
typedef struct QueueNode {
    LoginAttempt data;
    int priority;
    struct QueueNode* next;
} QueueNode;

typedef struct {
    QueueNode *front, *rear;
} Queue;

/* MODULE 6: TREE */
typedef struct TreeNode {
    char question[100];
    char category[50];
    struct TreeNode *left;
    struct TreeNode *right;
} TreeNode;

/* GLOBALS */
ListNode* head = NULL;
ListNode* tail = NULL;
ArrayStorage storeArray;
UserStats uniqueUsers[MAX_USERS];
int uniqueUserCount = 0;

char* blacklist[BLACKLIST_SIZE] = {
    "admin", "attacker1", "attacker2", "bot", "guest",
    "hacker", "oracle", "root", "sql", "support", "test", "user"
};

/* --- UTILS --- */

void clearScreen() { system(CLEAR_CMD); }

void waitForEnter() {
    printf("\n[Press ENTER to continue...]");
    getchar(); getchar();
}

void trim(char* str) {
    char* end;
    while(isspace((unsigned char)*str)) str++;
    if(*str == 0) return;
    end = str + strlen(str) - 1;
    while(end > str && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
}

int isFailure(char* status) {
    char temp[50]; strcpy(temp, status);
    for(int i=0; temp[i]; i++) temp[i]=toupper(temp[i]);
    return (strstr(temp, "FAIL") != NULL || strstr(temp, "ECHEC") != NULL);
}

/* --- MODULE 3: QUEUE --- */
void initQueue(Queue* q) { q->front = q->rear = NULL; }

void enqueuePriority(Queue* q, LoginAttempt log) {
    QueueNode* n = (QueueNode*)malloc(sizeof(QueueNode));
    n->data = log; n->next = NULL;
    int isInternal = (strncmp(log.ip, "192", 3)==0 || strncmp(log.ip, "10", 2)==0);
    n->priority = isInternal ? 0 : 1;
    if(!q->front || n->priority > q->front->priority) { n->next=q->front; q->front=n; }
    else { QueueNode* t=q->front; while(t->next && t->next->priority >= n->priority) t=t->next; n->next=t->next; t->next=n; }
}

/* --- LOGIC & LOADING --- */

int isBlacklistedBinary(char* target) {
    int l=0, r=BLACKLIST_SIZE-1, m;
    while(l<=r) {
        m=l+(r-l)/2; int res=strcmp(blacklist[m], target);
        if(res==0) return 1; if(res<0) l=m+1; else r=m-1;
    }
    return 0;
}

void processUniqueUsers() {
    uniqueUserCount = 0;
    for (int i = 0; i < storeArray.count; i++) {
        int idx = -1;
        for (int j = 0; j < uniqueUserCount; j++) {
            if (strcmp(uniqueUsers[j].username, storeArray.data[i].username) == 0) {
                idx = j; break;
            }
        }
        if (idx == -1 && uniqueUserCount < MAX_USERS) {
            idx = uniqueUserCount++;
            UserStats* u = &uniqueUsers[idx];
            strcpy(u->username, storeArray.data[i].username);
            u->is_blacklisted = isBlacklistedBinary(u->username);
            u->total_fails = 0; u->current_streak = 0; u->max_streak = 0;
        }

        UserStats* u = &uniqueUsers[idx];
        strcpy(u->last_ip, storeArray.data[i].ip);

        if (isFailure(storeArray.data[i].status)) {
            u->total_fails++;
            u->current_streak++;
            if (u->current_streak > u->max_streak) u->max_streak = u->current_streak;
        } else {
            u->current_streak = 0;
        }
    }
}

void insertList(LoginAttempt log) {
    ListNode* n = (ListNode*)malloc(sizeof(ListNode)); n->data=log; n->next=NULL;
    if(!head) { head=n; tail=n; } else { tail->next=n; tail=n; }
}

void loadDataCSV(const char* filename) {
    FILE* file = fopen(filename, "r");
    char line[256], *token;
    LoginAttempt log;
    Queue q; initQueue(&q);

    storeArray.count = 0; head = NULL; tail = NULL;

    if (!file) { printf("[ERROR] File '%s' not found.\n", filename); return; }
    fgets(line, sizeof(line), file);

    while (fgets(line, sizeof(line), file)) {
        token = strtok(line, ",;\n\r"); if(token) { strcpy(log.timestamp, token); trim(log.timestamp); }
        token = strtok(NULL, ",;\n\r"); if(token) { strcpy(log.username, token); trim(log.username); }
        token = strtok(NULL, ",;\n\r"); if(token) { strcpy(log.status, token); trim(log.status); }
        token = strtok(NULL, ",;\n\r"); if(token) { strcpy(log.ip, token); trim(log.ip); }

        insertList(log);
        if (storeArray.count < MAX_LOGS) storeArray.data[storeArray.count++] = log;
        enqueuePriority(&q, log);
    }
    fclose(file);
    processUniqueUsers();
    while(q.front) { QueueNode* t=q.front; q.front=q.front->next; free(t); }

    printf("[SUCCESS] Loaded %d logs.\n", storeArray.count);
    waitForEnter();
}

void printHistory() {
    printf("\n--- RAW HISTORY ---\n");
    for (int i = 0; i < storeArray.count; i++)
        printf("%s | %s | %s | %s\n", storeArray.data[i].timestamp, storeArray.data[i].username, storeArray.data[i].status, storeArray.data[i].ip);
    waitForEnter();
}

/* --- MODULE 2 & 4: STACK + SEARCH BENCHMARK --- */

void push(StackNode** top, LoginAttempt log) {
    StackNode* n=(StackNode*)malloc(sizeof(StackNode)); n->data=log; n->next=*top; *top=n;
}
void pop(StackNode** top) { if(*top){ StackNode* t=*top; *top=(*top)->next; free(t); } }

int isBlacklistedLinear(char* target) {
    for(int i=0; i<BLACKLIST_SIZE; i++) if(strcmp(blacklist[i], target) == 0) return 1;
    return 0;
}

void analyzeUser(char* target) {
    trim(target);
    printf("\n============================================\n");
    printf("  ANALYSIS REPORT: %s\n", target);
    printf("============================================\n");

    /* 1. MODULE 4: SEARCH BENCHMARK (Visible Comparison) */
    clock_t s, e;
    int bl=0;
    int iterations = 1000000; // 1 Million iterations

    printf("\n[MODULE 4] SEARCH PERFORMANCE (1,000,000 Iterations)\n");
    printf("--------------------------------------------\n");

    s = clock();
    for(int i=0; i<iterations; i++) bl=isBlacklistedLinear(target);
    e = clock();
    double tLin = ((double)(e-s))/CLOCKS_PER_SEC;

    s = clock();
    for(int i=0; i<iterations; i++) bl=isBlacklistedBinary(target);
    e = clock();
    double tBin = ((double)(e-s))/CLOCKS_PER_SEC;

    printf(" > Linear Search:  %.6f seconds\n", tLin);
    printf(" > Binary Search:  %.6f seconds\n", tBin);
    if(tBin < tLin) printf(" >> RESULT: Binary Search is faster.\n");
    else printf(" >> RESULT: Comparable speed (Small Dataset).\n");

    /* 2. MODULE 2: STACK ANALYSIS */
    printf("\n[MODULE 2] BEHAVIOR ANALYSIS (Stack History)\n");

    // Find User Stats
    UserStats* u = NULL;
    for(int i=0; i<uniqueUserCount; i++) {
        if(strcmp(uniqueUsers[i].username, target) == 0) { u = &uniqueUsers[i]; break; }
    }

    if (!u) {
        printf(" [ERROR] User not found in logs.\n");
    } else {
        printf(" > Blacklisted:     %s\n", u->is_blacklisted ? "YES" : "NO");
        printf(" > Max Streak:      %d consecutive failures\n", u->max_streak);

        printf("\n [FINAL VERDICT]: ");
        if (u->max_streak >= THRESHOLD) {
            printf("SUSPICIOUS (Brute Force detected in history)\n");
        } else if (u->is_blacklisted) {
            printf("ATTACKER (Blacklisted User)\n");
        } else {
            printf("NORMAL (Clean Record)\n");
        }
    }
    waitForEnter();
}

/* --- MODULE 5: SORTING BENCHMARK --- */

void swap(UserStats* a, UserStats* b) { UserStats t=*a; *a=*b; *b=t; }

void bubbleSort(UserStats arr[], int n) {
    for(int i=0; i<n-1; i++) for(int j=0; j<n-i-1; j++) if(arr[j].total_fails < arr[j+1].total_fails) swap(&arr[j],&arr[j+1]);
}
void insertionSort(UserStats arr[], int n) {
    for(int i=1; i<n; i++) { UserStats k=arr[i]; int j=i-1; while(j>=0 && arr[j].total_fails<k.total_fails){arr[j+1]=arr[j];j--;} arr[j+1]=k; }
}
int partition(UserStats arr[], int l, int h) {
    int p=arr[h].total_fails, i=l-1; for(int j=l; j<h; j++) if(arr[j].total_fails>=p){i++; swap(&arr[i],&arr[j]);} swap(&arr[i+1],&arr[h]); return i+1;
}
void quickSort(UserStats arr[], int l, int h) {
    if(l<h){int pi=partition(arr,l,h); quickSort(arr,l,pi-1); quickSort(arr,pi+1,h);}
}
void merge(UserStats arr[], int l, int m, int r) {
    int n1=m-l+1, n2=r-m; UserStats L[50], R[50];
    for(int i=0; i<n1; i++) L[i]=arr[l+i]; for(int j=0; j<n2; j++) R[j]=arr[m+1+j];
    int i=0, j=0, k=l; while(i<n1&&j<n2){if(L[i].total_fails>=R[j].total_fails)arr[k++]=L[i++];else arr[k++]=R[j++];}
    while(i<n1)arr[k++]=L[i++]; while(j<n2)arr[k++]=R[j++];
}
void mergeSort(UserStats arr[], int l, int r) {
    if(l<r){int m=l+(r-l)/2; mergeSort(arr,l,m); mergeSort(arr,m+1,r); merge(arr,l,m,r);}
}

void runSortingBenchmark() {
    UserStats temp[MAX_USERS];
    int n = uniqueUserCount;
    int loops = 50000; // Increased loops for visibility

    if(n == 0) { printf("No data.\n"); return; }

    printf("\n============================================\n");
    printf("  SORTING ALGORITHMS BENCHMARK\n");
    printf("  (Ranking Users by Total Failures)\n");
    printf("  Stress Test: %d iterations per Algo\n", loops);
    printf("============================================\n");

    clock_t s, e;

    s=clock(); for(int k=0; k<loops; k++){ memcpy(temp,uniqueUsers,sizeof(uniqueUsers)); bubbleSort(temp,n); } e=clock();
    printf(" 1. Bubble Sort:    %.4f seconds \n", ((double)(e-s))/CLOCKS_PER_SEC);

    s=clock(); for(int k=0; k<loops; k++){ memcpy(temp,uniqueUsers,sizeof(uniqueUsers)); insertionSort(temp,n); } e=clock();
    printf(" 2. Insertion Sort: %.4f seconds \n", ((double)(e-s))/CLOCKS_PER_SEC);

    s=clock(); for(int k=0; k<loops; k++){ memcpy(temp,uniqueUsers,sizeof(uniqueUsers)); quickSort(temp,0,n-1); } e=clock();
    printf(" 3. Quick Sort:     %.4f seconds \n", ((double)(e-s))/CLOCKS_PER_SEC);

    s=clock(); for(int k=0; k<loops; k++){ memcpy(temp,uniqueUsers,sizeof(uniqueUsers)); mergeSort(temp,0,n-1); } e=clock();
    printf(" 4. Merge Sort:     %.4f seconds \n", ((double)(e-s))/CLOCKS_PER_SEC);

    printf("\n--------------------------------------------\n");
    printf("  TOP 5 HIGHEST RISK USERS\n");
    printf("--------------------------------------------\n");
    for(int i=0; i<5 && i<n; i++) {
        printf(" #%d. %-15s | Total Failures: %d\n", i+1, temp[i].username, temp[i].total_fails);
    }
    waitForEnter();
}

/* --- MODULE 6: TREE CLASSIFICATION --- */

TreeNode* createTreeNode(char* question, char* category) {
    TreeNode* n = (TreeNode*)malloc(sizeof(TreeNode));
    if (question) strcpy(n->question, question); else n->question[0] = '\0';
    if (category) strcpy(n->category, category); else n->category[0] = '\0';
    n->left = n->right = NULL;
    return n;
}

TreeNode* buildDecisionTree() {
    TreeNode* root = createTreeNode("Is Blacklisted?", NULL);
    root->left = createTreeNode(NULL, "ATTACKER");
    root->right = createTreeNode("Max Streak >= 3?", NULL);

    root->right->left = createTreeNode("SUSPECT", "SUSPECT");

    root->right->right = createTreeNode("Total Failures > 5?", NULL);
    root->right->right->left = createTreeNode(NULL, "SUSPECT");
    root->right->right->right = createTreeNode(NULL, "NORMAL");
    return root;
}

char* traverseTree(TreeNode* node, UserStats u) {
    if (node->category[0] != '\0') return node->category;

    if (strcmp(node->question, "Is Blacklisted?") == 0) {
        return u.is_blacklisted ? traverseTree(node->left, u) : traverseTree(node->right, u);
    }
    else if (strcmp(node->question, "Max Streak >= 3?") == 0) {
        return (u.max_streak >= THRESHOLD) ? traverseTree(node->left, u) : traverseTree(node->right, u);
    }
    else if (strcmp(node->question, "Total Failures > 5?") == 0) {
        return (u.total_fails > 5) ? traverseTree(node->left, u) : traverseTree(node->right, u);
    }
    return "UNKNOWN";
}

void printClassificationTable() {
    TreeNode* root = buildDecisionTree();
    char cols[3][MAX_USERS][50];
    int counts[3] = {0};

    for (int i = 0; i < uniqueUserCount; i++) {
        char* cat = traverseTree(root, uniqueUsers[i]);
        if (strcmp(cat, "ATTACKER") == 0) strcpy(cols[0][counts[0]++], uniqueUsers[i].username);
        else if (strcmp(cat, "SUSPECT") == 0) strcpy(cols[1][counts[1]++], uniqueUsers[i].username);
        else strcpy(cols[2][counts[2]++], uniqueUsers[i].username);
    }

    printf("\n %-20s | %-20s | %-20s \n", "ATTACKER", "SUSPECT", "NORMAL");
    printf("==================================================================\n");
    int maxR = counts[0]; if(counts[1]>maxR) maxR=counts[1]; if(counts[2]>maxR) maxR=counts[2];
    for(int i=0; i<maxR; i++) {
        printf(" %-20s | %-20s | %-20s \n", (i<counts[0])?cols[0][i]:"", (i<counts[1])?cols[1][i]:"", (i<counts[2])?cols[2][i]:"");
    }
    waitForEnter();
}

/* --- MODULE 7: GRAPH (BFS) --- */
void printGraph() {
    printf("\n--- MODULE 7: GRAPH ANALYSIS (BFS) ---\n");
    for(int start=0; start<uniqueUserCount; start++) {
        int q[MAX_USERS], visited[MAX_USERS]={0}, f=0, r=0, neighbors=0;
        printf("[%s] IP: %s", uniqueUsers[start].username, uniqueUsers[start].last_ip);

        visited[start]=1; q[r++]=start;
        while(f < r) {
            int curr = q[f++];
            for(int i=0; i<uniqueUserCount; i++) {
                if(!visited[i] && strcmp(uniqueUsers[curr].last_ip, uniqueUsers[i].last_ip)==0) {
                    visited[i]=1; q[r++]=i;
                    if(!neighbors) { printf(" --> Linked: "); neighbors=1; }
                    printf("%s, ", uniqueUsers[i].username);
                }
            }
        }
        if(!neighbors) printf(" (Isolated)");
        printf("\n");
    }
    waitForEnter();
}

/* --- MAIN --- */
int main() {
    int choice; char name[50];
    clearScreen(); printf("Loading...\n"); loadDataCSV("dataset.csv");

    do {
        clearScreen();
        printf("\n=== MALICIOUS LOGIN DETECTOR ===\n");
        printf("1. View Raw History\n");
        printf("2. Analyze User \n");
        printf("3. Classification Table \n");
        printf("4. Graph View \n");
        printf("5. Sorting Benchmark \n");
        printf("6. Reload CSV\n");
        printf("0. Exit\n");
        printf("Choice: "); scanf("%d", &choice);

        switch(choice) {
            case 1: printHistory(); break;
            case 2: printf("Username: "); scanf("%s", name); analyzeUser(name); break;
            case 3: printClassificationTable(); break;
            case 4: printGraph(); break;
            case 5: runSortingBenchmark(); break;
            case 6: loadDataCSV("dataset.csv"); break;
            case 0: break;
            default: printf("Invalid choice.\n"); waitForEnter();
        }
    } while(choice != 0);
    return 0;
}
