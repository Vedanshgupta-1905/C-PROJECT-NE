#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


struct Seat {
    int row;
    int col;
    int rollNo;
};

// Student record
struct Student {
    int rollNo;
    char name[50];
    int row;
    int col;
};

// -----------------------------------------
// GLOBAL VARIABLES
// -----------------------------------------

struct Seat **hall = NULL;       
struct Student *students = NULL;  
int studentCount = 0;             

int rows = 0, cols = 0;

const char *STUDENT_FILE = "students.dat";        // binary file
const char *LOG_FILE     = "allocation_log.txt";  // text log

// -----------------------------------------
// FUNCTION DECLARATIONS
// -----------------------------------------

void setupHall();
void showMenu();

void loadStudentsFromFile();
void saveStudentsToFile();

void logAction(const char *action, int rollNo, int row, int col);
void viewLog();

int  findNextEmptySeat(int *outRow, int *outCol);
int  findStudentIndexByRoll(int rollNo);

void allocateSeat();
void deallocateSeat();

void displayHall();
void searchStudent();
void freeMemory();

// -----------------------------------------
// HALL SETUP
// -----------------------------------------

void setupHall() {
    int i, j;

    printf("Enter number of rows in hall: ");
    scanf("%d", &rows);

    printf("Enter number of columns in hall: ");
    scanf("%d", &cols);


    hall = (struct Seat **)malloc(rows * sizeof(struct Seat *));
    if (hall == NULL) {
        printf("Memory allocation failed.\n");
        exit(1);
    }

 
    for (i = 0; i < rows; i++) {
        hall[i] = (struct Seat *)malloc(cols * sizeof(struct Seat));
        if (hall[i] == NULL) {
            printf("Memory allocation failed.\n");
            exit(1);
        }
        for (j = 0; j < cols; j++) {
            hall[i][j].row = i;
            hall[i][j].col = j;
            hall[i][j].rollNo = 0;
        }
    }

    printf("Hall created with %d rows and %d columns.\n", rows, cols);
}

// -----------------------------------------
// MENU DISPLAY
// -----------------------------------------

void showMenu() {
    printf("\n========== STUDENT SEATING SYSTEM ==========\n");
    printf("1. Allocate Seat\n");
    printf("2. Deallocate Seat (Remove Student)\n");
    printf("3. Display Hall\n");
    printf("4. Search Student\n");
    printf("5. View Audit Log\n");
    printf("0. Exit\n");
}


void loadStudentsFromFile() {
    FILE *fp = fopen(STUDENT_FILE, "rb");
    if (fp == NULL) {
        printf("No existing students.dat found. Starting fresh.\n");
        return;
    }

    if (fread(&studentCount, sizeof(int), 1, fp) != 1) {
        printf("Error reading student count from file.\n");
        fclose(fp);
        studentCount = 0;
        return;
    }

    if (studentCount > 0) {
        students = (struct Student *)malloc(studentCount * sizeof(struct Student));
        if (students == NULL) {
            printf("Memory allocation failed while loading students.\n");
            fclose(fp);
            exit(1);
        }

        if (fread(students, sizeof(struct Student), studentCount, fp) != (size_t)studentCount) {
            printf("Error reading student records from file.\n");
            fclose(fp);
            free(students);
            students = NULL;
            studentCount = 0;
            return;
        }


        for (int i = 0; i < studentCount; i++) {
            int r = students[i].row;
            int c = students[i].col;
            if (r >= 0 && r < rows && c >= 0 && c < cols) {
                hall[r][c].rollNo = students[i].rollNo;
            }
        }

        printf("Loaded %d students from binary file.\n", studentCount);
    }

    fclose(fp);
}

// -----------------------------------------
// BINARY FILE: SAVE STUDENTS
// -----------------------------------------

void saveStudentsToFile() {
    FILE *fp = fopen(STUDENT_FILE, "wb");
    if (fp == NULL) {
        printf("Error opening student file for writing.\n");
        return;
    }


    fwrite(&studentCount, sizeof(int), 1, fp);


    if (studentCount > 0 && students != NULL) {
        fwrite(students, sizeof(struct Student), studentCount, fp);
    }

    fclose(fp);
}

// -----------------------------------------
// LOG FILE (TEXT, APPEND-ONLY)
// -----------------------------------------

void logAction(const char *action, int rollNo, int row, int col) {
    FILE *fp = fopen(LOG_FILE, "a");
    if (fp == NULL) {
        printf("Error opening log file.\n");
        return;
    }

    time_t now = time(NULL);
    struct tm *t = localtime(&now);


    fprintf(fp,
            "[%04d-%02d-%02d %02d:%02d:%02d] %s - Roll: %d Seat(%d,%d)\n",
            t->tm_year + 1900,
            t->tm_mon + 1,
            t->tm_mday,
            t->tm_hour,
            t->tm_min,
            t->tm_sec,
            action,
            rollNo,
            row,
            col);

    fclose(fp);
}

void viewLog() {
    FILE *fp = fopen(LOG_FILE, "r");
    if (fp == NULL) {
        printf("No log file found.\n");
        return;
    }

    char line[256];
    printf("\n----------- ALLOCATION LOG -----------\n");
    while (fgets(line, sizeof(line), fp) != NULL) {
        printf("%s", line);
    }
    printf("----------- END OF LOG --------------\n");

    fclose(fp);
}

// -----------------------------------------
// HELPER FUNCTIONS
// -----------------------------------------


int findNextEmptySeat(int *outRow, int *outCol) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (hall[i][j].rollNo == 0) {
                *outRow = i;
                *outCol = j;
                return 1; 
            }
        }
    }
    return 0;
}


int findStudentIndexByRoll(int rollNo) {
    for (int i = 0; i < studentCount; i++) {
        if (students[i].rollNo == rollNo) {
            return i;
        }
    }
    return -1;
}

// -----------------------------------------
// ALLOCATE SEAT
// -----------------------------------------

void allocateSeat() {
    int roll;
    char name[50];
    int r, c;

    printf("Enter Roll Number: ");
    scanf("%d", &roll);


    if (findStudentIndexByRoll(roll) != -1) {
        printf("A student with this roll number already exists.\n");
        return;
    }

    printf("Enter Name (no spaces): ");
    scanf("%s", name);

    if (!findNextEmptySeat(&r, &c)) {
        printf("No empty seat available. Hall is full.\n");
        return;
    }


    struct Student *temp = (struct Student *)realloc(
        students,
        (studentCount + 1) * sizeof(struct Student)
    );
    if (temp == NULL) {
        printf("Memory allocation failed while adding student.\n");
        return;
    }
    students = temp;

    students[studentCount].rollNo = roll;
    strcpy(students[studentCount].name, name);
    students[studentCount].row = r;
    students[studentCount].col = c;

    hall[r][c].rollNo = roll;

    studentCount++;

    saveStudentsToFile();

    logAction("Allocated", roll, r, c);

    printf("Seat allocated to %s (Roll %d) at Row %d, Col %d.\n",
           name, roll, r, c);
}

// -----------------------------------------
// DEALLOCATE SEAT (REMOVE STUDENT)
// -----------------------------------------

void deallocateSeat() {
    int roll;
    printf("Enter Roll Number to deallocate: ");
    scanf("%d", &roll);

    int index = findStudentIndexByRoll(roll);
    if (index == -1) {
        printf("No student found with this roll number.\n");
        return;
    }

    int r = students[index].row;
    int c = students[index].col;

    if (r >= 0 && r < rows && c >= 0 && c < cols) {
        hall[r][c].rollNo = 0;
    }

    logAction("Deallocated", roll, r, c);

    for (int i = index; i < studentCount - 1; i++) {
        students[i] = students[i + 1];
    }

    studentCount--;

    if (studentCount > 0) {
        struct Student *temp = (struct Student *)realloc(
            students,
            studentCount * sizeof(struct Student)
        );
        if (temp == NULL) {
            printf("Warning: could not shrink memory, but data is still valid.\n");

        } else {
            students = temp;
        }
    } else {
        free(students);
        students = NULL;
    }

    
    saveStudentsToFile();

    printf("Student with Roll %d removed and seat freed.\n", roll);
}

// -----------------------------------------
// DISPLAY HALL
// -----------------------------------------

void displayHall() {
    printf("\nCurrent Hall Layout:\n\n");

    for (int i = 0; i < rows; i++) {
        char rowLetter = 'A' + i;
        for (int j = 0; j < cols; j++) {
            if (hall[i][j].rollNo == 0) {
                printf("%c%02d(O)  ", rowLetter, j + 1);  // empty
            } else {
                printf("%c%02d(X)  ", rowLetter, j + 1);  // occupied
            }
        }
        printf("\n");
    }
}

// -----------------------------------------
// SEARCH STUDENT
// -----------------------------------------

void searchStudent() {
    int roll;
    printf("Enter Roll Number to search: ");
    scanf("%d", &roll);

    int index = findStudentIndexByRoll(roll);
    if (index == -1) {
        printf("Student not found.\n");
        return;
    }

    struct Student s = students[index];
    printf("\nStudent found:\n");
    printf("Roll: %d\n", s.rollNo);
    printf("Name: %s\n", s.name);
    printf("Seat: Row %d, Col %d\n", s.row, s.col);
}

// -----------------------------------------
// FREE MEMORY
// -----------------------------------------

void freeMemory() {
    if (hall != NULL) {
        for (int i = 0; i < rows; i++) {
            free(hall[i]);
        }
        free(hall);
        hall = NULL;
    }

    if (students != NULL) {
        free(students);
        students = NULL;
    }
}

// -----------------------------------------
// MAIN FUNCTION
// -----------------------------------------

int main() {
    int choice;

    setupHall();


    loadStudentsFromFile();

    while (1) {
        showMenu();
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                allocateSeat();
                break;
            case 2:
                deallocateSeat();
                break;
            case 3:
                displayHall();
                break;
            case 4:
                searchStudent();
                break;
            case 5:
                viewLog();
                break;
            case 0:
              
                saveStudentsToFile();
                freeMemory();
                printf("Exiting program...\n");
                return 0;
            default:
                printf("Invalid choice. Try again.\n");
        }
    }

    return 0;
}
