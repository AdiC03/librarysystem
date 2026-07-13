#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// Hash define used for better memory/speed efficiency
#define MAX_TITLE  100
#define MAX_AUTHOR  50
#define MAX_NAME    50

const int CAPACITY = 10;
const int MAX_BOOKS = 5;
int global_id = 1;

typedef struct {
    char bookName[MAX_TITLE];
    char author[MAX_NAME];
    int id;
    bool isReserved;
} Book;


// 1 = librarian, 0 = student
typedef struct {
    char userName[MAX_NAME]; // should be unique
    unsigned long passHash;
    bool isLibrarian;
    int checkedOutBooks[5]; // Stores the IDs of the checked-out books (using MAX_BOOKS limit)
    int numCheckedOut;      // Keeps track of how many books are currently in the array
} User;

// Lists
typedef struct {
    Book *data;
    size_t size;
    size_t capacity;
} Catalog;

typedef struct {
    User *data;
    size_t size;
    size_t capacity;
} UserList;

// To populate library.txt
// id1 bookName1 author1 isReserved1
// id2 bookName2 author2 isReserved2
// ...

// To populate users.txt
// userName1 passHash1 isLibrarian1 bookList1
// userName2 passHash2 isLibrarian2 bookList2


// functions
// student
void checkout(Catalog *catalog, User *user);
void bookReturn(Catalog *catalog, User *user, int bookId);

// librarian
void addBook(Catalog *catalog);
void deleteBook(Catalog *catalog);

// new user
void createAccount(UserList *list);

// misc
void deleteAccount(UserList *list, User *curruser, Catalog *catalog);
int login(UserList *list);
unsigned long simple_hash(const char *str);

void saveUsers(UserList *list, const char *filename);
void loadUsers(UserList *list, const char *filename);
void saveBooks(Catalog *catalog, const char *filename);
void loadBooks(Catalog *catalog, const char *filename);

// Main driver for program 
int main()
{
    Catalog cat;
    UserList uList;
    
    const char *userFile = "users.txt";
    const char *libraryList = "library.txt";
    
    // 1. Always initialize memory first
    uList.size = 0;
    uList.capacity = CAPACITY;
    uList.data = (User *)malloc(CAPACITY * sizeof(User));
    
    cat.size = 0;
    cat.capacity = CAPACITY;
    cat.data = (Book *)malloc(CAPACITY * sizeof(Book));
    
    // 2. Load data from files (will just skip if files are empty/missing)
    loadUsers(&uList, userFile);
    loadBooks(&cat, libraryList);
    
    int keypress = -1;
    while (keypress != 0) {
        int role;
        printf("Welcome to the library! Press 1 to login, 2 to create an account, or press 0 to quit program.\n");
        scanf("%d", &keypress);
        
        if (keypress == 1) {
            int indexOfUser = login(&uList);
            if (indexOfUser == -1) {
                continue; // login unsuccessful
            }
            
            // Load up User
            User *currUser = &uList.data[indexOfUser];
            
            if (!(currUser->isLibrarian)) {
                int operation = -1;
                // Operations include checking out a book, returning a book, deleting account, "logging out"
                while (operation != 0) {
                    printf("Press 1 to check out a book, 2 to return a book, 3 to delete your account, 0 to log out.\n");
                    scanf("%d", &operation);
                    // 0 automatically "logs out"
                    switch (operation) {
                        case 0:
                            break;
                        case 1:
                            checkout(&cat, currUser);
                            break;
                        case 2: {
                            char currBookTitle [MAX_TITLE];
                            printf("Please enter the title of the book to return:\n");
                            scanf("%s", currBookTitle);
                            
                            // Find bookId corresponding with title
                            bool bookIsThere = false;
                            int bookid;
                            for (size_t i = 0; i < cat.size; i++) {
                                if (strcmp(cat.data[i].bookName, currBookTitle) == 0) {
                                    bookid = cat.data[i].id;
                                    bookIsThere = true;
                                    break;
                                }
                            }
                            
                            // Book is not there 
                            if (!bookIsThere) {
                                printf("Book is not in catalog. Please try again.\n");
                                break;
                            }
                            
                            bookReturn(&cat, currUser, bookid);
                            break;
                        }
                        case 3:
                            deleteAccount(&uList, currUser, &cat);
                            break;
                        default:
                            printf("Invalid key, try again.\n");
                    }
                }
            }
            
            else {
                int operation = -1;
                while (operation != 0) {
                // Operations include adding a book to catalog, removing a book, deleting account
                printf("Press 1 to add a book, 2 to delete a book, 3 to delete your account, 0 to log out.\n");
                scanf("%d", &operation);
                // 0 automatically "logs out"
                switch (operation) {
                    case 0:
                        break;
                    case 1:
                        addBook(&cat);
                        break;
                    case 2:
                        deleteBook(&cat);
                        break;
                    case 3:
                        deleteAccount(&uList, currUser, &cat);
                        operation = 0; // automatically logout
                        break;
                    default:
                        printf("Invalid key, try again.\n");
                    }
                }
            }
        }
        
        else if (keypress == 2) {
            createAccount(&uList);
        }
        
        else if (keypress == 0) {
            break;
        }
        
        else {
            printf("Invalid key, try again.\n");
        }
    
    }
    
    // 3. Save data right before exiting
    saveUsers(&uList, userFile);
    saveBooks(&cat, libraryList);
    
    free(cat.data);
    free(uList.data);
    return 0;

}

void checkout(Catalog *catalog, User *user) {
    printf("--- checkout ---");
    
    char currBookTitle [MAX_TITLE];
    printf("Please enter the title of the book to check out:\n");
    scanf("%99s", currBookTitle);
    
    // Find bookId corresponding with title
    bool bookIsThere = false;
    bool reserved = false;
    int bookid;
    for (size_t i = 0; i < catalog->size; i++) {
        if (strcmp(catalog->data[i].bookName, currBookTitle) == 0) {
            bookid = catalog->data[i].id;
            bookIsThere = true;
            if (catalog->data[i].isReserved == true) {
                reserved = true;
            }
            break;
        }
    }
    
    // Book is not there 
    if (!bookIsThere) {
        printf("Book is not in catalog. Please try again.\n");
        return;
    }
    
    // First check if user can check out any books
    if (user->numCheckedOut + 1 > MAX_BOOKS) {
        printf("User cannot check out any more books.\n");
        return;
    }
    
    // Check if the book is already checked out 
    if (reserved) {
        printf ("Book is already reserved. Please check out another book.\n");
        return;
    }
    
    // Loop through catalog to assign book as reserved 
    // (and also add it to the user queue)
    for (size_t i = 0; i < catalog->size; i++) {
        if (catalog->data[i].id == bookid) {
            catalog->data[i].isReserved = true;
            break; // Book found and updated, stop searching the catalog
        }
    }
    
    user->checkedOutBooks[user->numCheckedOut] = bookid;
    user->numCheckedOut++;
    
}


void bookReturn(Catalog *catalog, User *user, int bookId) {
    printf("--- bookReturn ---\n");
    
    // Using true/false since you included <stdbool.h>
    bool successMessage = false; 
    
    // Find book id in the user and then do the actual return
    for (size_t i = 0; i < user->numCheckedOut; i++) {
        
        // User has the book
        if (user->checkedOutBooks[i] == bookId) {
            
            // Shift down (to "eliminate" this book from what you have)
            for (size_t j = i; j < user->numCheckedOut - 1; j++) {
                user->checkedOutBooks[j] = user->checkedOutBooks[j + 1];
            }
            
            // Update checkout number
            user->numCheckedOut--;
            
            // Update catalog to indicate it is available
            // Note: use the arror operator since data is a pointer
            // But the dot operator is used since you are accessing the attribute
            for (size_t k = 0; k < catalog->size; k++) {
                if (catalog->data[k].id == bookId) {
                    catalog->data[k].isReserved = false;
                    break; // Book found and updated, stop searching the catalog
                }
            }
            
            successMessage = true;
            break; // Book returned, stop searching the user's list
        }
    }
    
    if (successMessage) {
        printf("Book returned successfully!\n");
    }
    else {
        printf("You don't have this book. Please try again.\n");
    }
}


void addBook(Catalog *catalog) {
    
    // Resize first
    if (catalog->size == catalog->capacity) {
        // new capacity (double old one)
        catalog->capacity *= 2;
        
        // temp reassignments
        Book *temp = (Book *)realloc(catalog->data, catalog->capacity * sizeof(Book));
        // Fail safe
        if (temp == NULL) {
            perror("Memory reallocation failed.");
            free(catalog->data); // Clean up existing block before exiting
            exit(EXIT_FAILURE);
        }
        catalog->data = temp;
    }
    
    Book newBook;
    printf("Please type the title to add:\n");
    scanf("%99s", newBook.bookName);
    printf("Please type in author of book:\n");
    scanf("%s", newBook.author);
    newBook.id = global_id;
    global_id++;
    newBook.isReserved = false;
    
    catalog->data[catalog->size] = newBook;
    catalog->size++;
    // Finish adding new book to end of catalog
}

void deleteBook(Catalog *catalog) {
    printf("--- deleteBook ---");
    
    char bookName [MAX_TITLE];
    printf("Please type the title to delete:\n");
    scanf("%99s", bookName);
    
    // First check to see if book is there
    bool found = false;
    int index = -1;
    for (size_t i = 0; i < catalog->size; i++) {
        if (strcmp(catalog->data[i].bookName, bookName) == 0) {
            index = i;
            found = true;
            break;
        }
    }
    
    if (!found) {
        printf("Book was not found. Please try again.\n");
        return;
    }
    
    // If book is reserved, it cannot be deleted
    if (catalog->data[index].isReserved == true) {
        printf("Book is currently reserved and cannot be deleted.\n");
        return;
    }
    
    // Shift down the books to delete them from the catalogs array
    // Also, doesn't redo the ids of the books
    for (size_t i = index; i < catalog->size - 1; i++) {
        catalog->data[i] = catalog->data[i + 1];
    }
    
    catalog->size--;
    printf("Book '%s' successfully deleted.\n", bookName);
    
}

void createAccount(UserList *list) {
    printf("--- createAccount --- \n");
    
    // Resize first
    if (list->size == list->capacity) {
        // new capacity (double old one)
        list->capacity *= 2;
        
        // temp reassignments
        User *temp = (User *)realloc(list->data, list->capacity * sizeof(User));
        // Fail safe
        if (temp == NULL) {
            perror("Memory reallocation failed");
            free(list->data); // Clean up existing block before exiting
            exit(EXIT_FAILURE);
        }
        list->data = temp;
    }
    
    int role = 0;
    User newUser;
    while (role != 1 && role != 2) {
        bool skip_outer = false; // for taken username
        printf("Press 1 if you are a librarian or 2 if you are a student:\n");

        scanf("%d", &role);
        if (role != 1 && role != 2) {
            printf("Invalid entry, please try again.\n");
            role = 0;
            continue;
        }
        
        char uName [MAX_NAME];
        
        printf("Please enter a username:\n");
        scanf("%s", uName);
        
        // Have a check to add a unique username
        for (int i = 0; i < list->size; i++) {
            if (strcmp(list->data[i].userName, uName) == 0) {
                printf("Username already taken, please try again.\n");
                skip_outer = true;
                break;
            }
        }
        
        if (skip_outer) {
            role = 0;
            continue;
        }
        
        strcpy(newUser.userName, uName);
        char temp [MAX_NAME];
        
        printf("Please enter a password:\n");
        scanf("%s", temp);
        newUser.passHash = simple_hash(temp);
        if (role == 1) {
            newUser.isLibrarian = true;
        }
        else if (role == 2) {
            newUser.isLibrarian = false;
        }
        newUser.numCheckedOut = 0;
        
    }
    
    // Add user to list of users
    list->data[list->size] = newUser;
    list->size++;
    printf("Account created successfully!\n");
}

void deleteAccount(UserList *list, User *curruser, Catalog *catalog) {
    printf("--- deleteAccount --- \n");
    
    int confirm;
    printf("Are you sure you want to permanently delete your account? Press 1 for Yes, 0 for No:\n");
    scanf("%d", &confirm);
    
    if (confirm != 1) {
        printf("Account deletion cancelled.\n");
        return;
    }
    
    int currIndex;
    // First find the list of users from list
    for (size_t i = 0; i < list->size; i++) {
         if (strcmp(list->data[i].userName, curruser->userName) == 0) {
             currIndex = i;
             break;
         }
    }
    
    // Reallocate the checkedout books to the catalog (if any)
    for (int i = curruser->numCheckedOut - 1; i >= 0; i--) {
        bookReturn(catalog, curruser, curruser->checkedOutBooks[i]);
    }
    
    // Shift all the array elements down one (from the currentIndex onwards)
    for (size_t i = currIndex; i < list->size - 1; i++) {
        list->data[i] = list->data[i + 1];
    }
    
    list->size--;
    printf("Account successfully deleted.\n");
    
}

// return index of user
int login(UserList *list) {
    printf("--- Login --- \n");
    char uName [MAX_NAME];
    char pWord [MAX_NAME];
    
    printf("Please enter your username:\n");
    scanf("%s", uName);
    printf("Please enter your password:\n");
    scanf("%s", pWord);
    
    for (int i = 0; i < list->size; i++) {
        if (strcmp(list->data[i].userName, uName) == 0) {
            unsigned long pHash = simple_hash(pWord);
            if (pHash == list->data[i].passHash) {
                printf("Auth successful!\n");
                return i;
            }
        }
    }
    printf("Either incorrect username or password, please try again.\n");
    return -1;
    
}

// 64 bit (16 character long hash) (courtesy of jippity)
unsigned long simple_hash(const char *str) {
    unsigned long hash = 5381;
    int c;

    while ((c = *str++)) {
        // hash * 33 + c
        hash = ((hash << 5) + hash) + c; 
    }

    return hash;
}

// Overwrites the save file each time
void saveUsers(UserList *list, const char *filename) {
    
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        perror("Could not open users file for saving");
        return;
    }
    
    for (size_t i = 0; i < list->size; i++) {
        User u = list->data[i]; // current user
        
        // Write the base user info PLUS how many books they have
        fprintf(file, "%s %lu %d %d", u.userName, u.passHash, u.isLibrarian, u.numCheckedOut);
        
        // Loop through and write each book ID on the same line
        for (int j = 0; j < u.numCheckedOut; j++) {
            fprintf(file, " %d", u.checkedOutBooks[j]);
        }
        fprintf(file, "\n"); // End the line for this user
    }
    fclose(file);
}

void loadUsers(UserList *list, const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        return;
    }
    
    User tempUser;
    int isLib;
    
    // 4 core items: Name, Hash, Librarian status, and Number of checked out books
    while (fscanf(file, "%s %lu %d %d", tempUser.userName, &tempUser.passHash, &isLib, &tempUser.numCheckedOut) == 4) {
        tempUser.isLibrarian = (bool)isLib;
        
        // Now that we know numCheckedOut, loop to read exactly that many book IDs
        for (int i = 0; i < tempUser.numCheckedOut; i++) {
            fscanf(file, "%d", &tempUser.checkedOutBooks[i]);
        }
        
        // Standard array resizing logic
        if (list->size == list->capacity) {
            list->capacity *= 2;
            list->data = (User *)realloc(list->data, list->capacity * sizeof(User));
        }
        
        list->data[list->size] = tempUser;
        list->size++;
    }
    fclose(file);
}

void saveBooks(Catalog *catalog, const char* filename) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) return;
    
    for (size_t i = 0; i < catalog->size; i++) {
        Book b = catalog->data[i]; // current book
        
        fprintf(file, "%d %s %s %d\n", b.id, b.bookName, b.author, b.isReserved);
        
    }
    fclose(file);
}

void loadBooks(Catalog *catalog, const char* filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        return;
    }
    
    Book tempBook;
    int isRes;
    
    while (fscanf(file, "%d %s %s %d", &tempBook.id, tempBook.bookName, tempBook.author, &isRes) == 4) {
        tempBook.isReserved = (bool)isRes;
        
        // Keep global_id updated so new books get a fresh ID
        if (tempBook.id >= global_id) {
            global_id = tempBook.id + 1;
        }
        
        if (catalog->size == catalog->capacity) {
            catalog->capacity *= 2;
            catalog->data = (Book *)realloc(catalog->data, catalog->capacity * sizeof(Book));
        }
        
        catalog->data[catalog->size] = tempBook;
        catalog->size++;
    }
    fclose(file);
}
