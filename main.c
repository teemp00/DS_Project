#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX_ORDERS 1000
#define NAME_LEN 50
#define DATE_LEN 20
#define TIME_LEN 20
#define HISTORY_FILE "orders.txt"
#define TOKEN_FILE "token_state.txt"
#define AUTH_FILE "users.txt"
#define PASS_LEN 64

typedef struct MenuItem {
    int id;
    char name[NAME_LEN];
    double price;
    int stock;
    struct MenuItem *next; 
} MenuItem;

typedef struct OrderItem {
    int itemId;
    char itemName[NAME_LEN];
    int quantity;
    double unitPrice;
    double subtotal;
    struct OrderItem *next;
} OrderItem;

typedef struct {
    int orderId;                 /* Daily token number */
    char date[DATE_LEN];
    char time[TIME_LEN];
    char orderType[16];          /* Dine-in or Parcel */
    int waiting;                 /* 1 = waiting for stock, 0 = ready */
    OrderItem *items;
    double total;
} Order;

typedef struct {
    Order data[MAX_ORDERS];
    int front, rear, count;
} OrderQueue;

typedef struct {
    Order data[MAX_ORDERS];
    int top;
} OrderStack;

void readLine(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    buffer[strcspn(buffer, "\n")] = '\0';
}

int readInt(const char *prompt);


/* -------------------- LOGIN AND PASSWORD MANAGEMENT -------------------- */

int savePasswords(const char managerPass[PASS_LEN],
                  const char employeePass[PASS_LEN]) {
    FILE *file = fopen(AUTH_FILE, "w");
    if (file == NULL) {
        printf("Error: cannot write to %s.\n", AUTH_FILE);
        return 0;
    }

    fprintf(file, "manager,%s\nemployee,%s\n", managerPass, employeePass);
    if (fclose(file) != 0) {
        printf("Error: could not finish saving %s.\n", AUTH_FILE);
        return 0;
    }
    return 1;
}

void getNewPassword(const char *label, char password[PASS_LEN]) {
    char confirm[PASS_LEN];
    while (1) {
        readLine(label, password, PASS_LEN);
        if (password[0] == '\0') {
            printf("Password cannot be empty. Please try again.\n");
            continue;
        }
        readLine("Confirm password: ", confirm, sizeof(confirm));
        if (strcmp(password, confirm) == 0)
            return;
        printf("Passwords do not match. Please try again.\n");
    }
}

/* Show registration before login when users.txt is missing or empty. */
int loadPasswords(char managerPass[PASS_LEN], char employeePass[PASS_LEN]) {
    FILE *file = fopen(AUTH_FILE, "r");
    char line[160], username[32], password[PASS_LEN];
    int gotManager = 0, gotEmployee = 0;
    int hasContent = 0;

    if (file != NULL) {
        while (fgets(line, sizeof(line), file) != NULL) {
            int i, nonSpace = 0;
            for (i = 0; line[i] != '\0'; i++) {
                if (!isspace((unsigned char)line[i])) {
                    nonSpace = 1;
                    break;
                }
            }
            if (!nonSpace) continue;

            hasContent = 1;
            if (sscanf(line, "%31[^,],%63[^\r\n]", username, password) == 2) {
                if (strcmp(username, "manager") == 0) {
                    snprintf(managerPass, PASS_LEN, "%s", password);
                    gotManager = 1;
                } else if (strcmp(username, "employee") == 0) {
                    snprintf(employeePass, PASS_LEN, "%s", password);
                    gotEmployee = 1;
                }
            }
        }
        fclose(file);
    }

    if (!hasContent) {
        int choice;
        while (1) {
            printf("\n===============================================\n");
            printf("                 REGISTRATION MENU\n");
            printf("===============================================\n");
            printf("No password file was found, or the file is empty.\n");
            printf("Register both accounts to continue.\n");
            printf("1. Register Manager and Employee passwords\n");
            printf("0. Exit Program\n");
            printf("===============================================\n");
            choice = readInt("Enter your choice: ");

            if (choice == 0) return 0;
            if (choice != 1) {
                printf("Invalid choice. Please select 1 or 0.\n");
                continue;
            }

            getNewPassword("Create MANAGER password: ", managerPass);
            getNewPassword("Create EMPLOYEE password: ", employeePass);
            if (!savePasswords(managerPass, employeePass)) return 0;
            printf("\nRegistration successful. Both accounts were saved in %s.\n", AUTH_FILE);
            return 1;
        }
    }

    if (!gotManager || !gotEmployee || managerPass[0] == '\0' || employeePass[0] == '\0') {
        printf("Error: %s is incomplete or damaged. Please restore both account entries.\n", AUTH_FILE);
        return 0;
    }
    return 1;
}

int login(const char *role, const char *correctPassword) {
    char password[PASS_LEN];
    const char *roleName = strcmp(role, "manager") == 0 ? "MANAGER" : "EMPLOYEE";

    for (int attempt = 1; attempt <= 3; attempt++) {
        printf("\n========== %s LOGIN ==========\n", roleName);
        readLine("Enter password: ", password, sizeof(password));
        if (strcmp(password, correctPassword) == 0) {
            printf("\n%s login successful.\n", roleName);
            return 1;
        }
        printf("Incorrect password. Attempts remaining: %d\n", 3 - attempt);
    }
    return 0;
}

void changePasswords(char managerPass[PASS_LEN],
                     char employeePass[PASS_LEN]) {
    char newManager[PASS_LEN], newEmployee[PASS_LEN];
    int choice;

    while (1) {
        printf("\n========== MANAGER: PASSWORD MANAGEMENT ==========\n");
        printf("1. Change MANAGER password\n");
        printf("2. Change EMPLOYEE password\n");
        printf("3. Change BOTH passwords\n");
        printf("0. Return to main menu\n");
        choice = readInt("Choose an option: ");

        if (choice == 0) return;
        if (choice < 1 || choice > 3) {
            printf("Invalid choice. Please select 0, 1, 2, or 3.\n");
            continue;
        }

        if (choice == 1 || choice == 3)
            getNewPassword("Enter new MANAGER password: ", newManager);
        if (choice == 2 || choice == 3)
            getNewPassword("Enter new EMPLOYEE password: ", newEmployee);

        if (choice == 1) snprintf(newEmployee, sizeof(newEmployee), "%s", employeePass);
        if (choice == 2) snprintf(newManager, sizeof(newManager), "%s", managerPass);

        if (savePasswords(newManager, newEmployee)) {
            snprintf(managerPass, PASS_LEN, "%s", newManager);
            snprintf(employeePass, PASS_LEN, "%s", newEmployee);
            printf("\nPassword update successful. Both account passwords are saved in %s.\n", AUTH_FILE);
        }
        return;
    }
}



void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen(void) {
    char buffer[8];
    readLine("\nPress Enter to continue...", buffer, sizeof(buffer));
}

int readInt(const char *prompt) {
    char buffer[100], *end;
    long value;
    while (1) {
        readLine(prompt, buffer, sizeof(buffer));
        value = strtol(buffer, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (buffer[0] != '\0' && *end == '\0' && value >= -2147483647L - 1 && value <= 2147483647L)
            return (int)value;
        printf("Invalid input. Please enter an integer.\n");
    }
}

double readDouble(const char *prompt) {
    char buffer[100], *end;
    double value;
    while (1) {
        readLine(prompt, buffer, sizeof(buffer));
        value = strtod(buffer, &end);
        while (isspace((unsigned char)*end)) end++;
        if (buffer[0] != '\0' && *end == '\0' && value >= 0)
            return value;
        printf("Invalid input. Please enter a non-negative number.\n");
    }
}

void getCurrentDateTime(char *date, int dateSize, char *timeText, int timeSize) {
    time_t now = time(NULL);
    struct tm *current = localtime(&now);
    if (current == NULL) {
        snprintf(date, dateSize, "Unknown");
        snprintf(timeText, timeSize, "Unknown");
        return;
    }
    strftime(date, dateSize, "%d-%m-%Y", current);
    strftime(timeText, timeSize, "%I:%M:%S %p", current);
}

/* The next token is saved separately so restarting the program on the same 
   date does not restart the token sequence. A new date starts from token 1. */
int loadNextDailyToken(void) {
    char today[DATE_LEN], savedDate[DATE_LEN];
    char timeText[TIME_LEN];
    int nextToken = 1;
    FILE *file;

    getCurrentDateTime(today, sizeof(today), timeText, sizeof(timeText));
    file = fopen(TOKEN_FILE, "r");
    if (file != NULL) {
        if (fscanf(file, "%19s %d", savedDate, &nextToken) != 2 ||
            strcmp(savedDate, today) != 0 || nextToken < 1)
            nextToken = 1;
        fclose(file);
    }
    return nextToken;
}

void saveNextDailyToken(int nextToken) {
    char today[DATE_LEN], timeText[TIME_LEN];
    FILE *file;
    getCurrentDateTime(today, sizeof(today), timeText, sizeof(timeText));
    file = fopen(TOKEN_FILE, "w");
    if (file == NULL) {
        printf("Warning: could not save the daily token counter.\n");
        return;
    }
    fprintf(file, "%s %d\n", today, nextToken);
    fclose(file);
}

/* -------------------- MENU LINKED LIST -------------------- */

MenuItem *createMenuItem(int id, const char *name, double price, int stock) {
    MenuItem *node = malloc(sizeof(MenuItem));
    if (node == NULL) {
        printf("Memory allocation failed.\n");
        return NULL;
    }
    node->id = id;
    snprintf(node->name, NAME_LEN, "%s", name);
    node->price = price;
    node->stock = stock;
    node->next = NULL;
    return node;
}


int sameName(char *a, char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) !=
            tolower((unsigned char)*b))
            return 0;

        a++;
        b++;
    }

    return *a == '\0' && *b == '\0';
}

void addMenuItem(MenuItem **head, int *nextId) {
    char name[NAME_LEN];

    readLine("Enter food name: ", name, sizeof(name));

    if (name[0] == '\0') {
        printf("Food name cannot be empty.\n");
        return;
    }

    MenuItem *current = *head;

    // Check whether the item already exists
    while (current != NULL) {
        if (sameName(current->name, name)) {

            printf("\nWARNING! An item with this name already exists.\n");
            printf("Existing Item: %s\n", current->name);
            printf("ID: %d | Price: %.2f | Stock: %d\n", current->id, current->price, current->stock);

            printf("\nAre both items the same?\n");
            printf("1. Yes, merge them (add quantities)\n");
            printf("2. No, add as a separate item\n");
            printf("0. Cancel\n");

            int choice = readInt("Enter your choice: ");

            if (choice == 1) {
                int stock = readInt("Enter additional quantity: ");

                if (stock < 0) {
                    printf("Stock cannot be negative.\n");
                    return;
                }

                current->stock += stock;

                printf("\nItems merged successfully!\n");
                printf("Food: %s\n", current->name);
                printf("Total available stock: %d\n", current->stock);

                return;
            }
            else if (choice == 2) {
                printf("\nAdding as a separate food item...\n");
                break;
            }
            else if (choice == 0) {
                printf("Operation cancelled. No changes made.\n");
                return;
            }
            else {
                printf("Invalid choice. Operation cancelled.\n");
                return;
            }
        }

        current = current->next;
    }

    // Create a new item
    double price = readDouble("Enter price: ");
    int stock = readInt("Enter current quantity in stock: ");

    if (stock < 0) {
        printf("Stock cannot be negative.\n");
        return;
    }

    MenuItem *node = createMenuItem(*nextId, name, price, stock);

    if (node == NULL) return;

    if (*head == NULL)
        *head = node;
    else {
        MenuItem *tail = *head;

        while (tail->next != NULL)
            tail = tail->next;

        tail->next = node;
    }

    printf("\nNew food item added successfully!\n");
    printf("Food: %s | ID: %d\n", name, *nextId);

    (*nextId)++;
}



void displayMenu(MenuItem *head) {
    if (head == NULL) {
        printf("\nThe menu is empty.\n");
        return;
    }
    printf("\n-------------------------- FOOD MENU --------------------------\n");
    printf("%-6s %-24s %12s %12s\n", "ID", "Food", "Price", "Remaining");
    printf("----------------------------------------------------------------\n");
    while (head != NULL) {
        printf("%-6d %-24s %12.2f %12d\n", head->id, head->name, head->price, head->stock);
        head = head->next;
    }
    printf("----------------------------------------------------------------\n");
}

MenuItem *findMenuItem(MenuItem *head, int id) {
    while (head != NULL) {
        if (head->id == id) return head;
        head = head->next;
    }
    return NULL;
}

int countDifferences(char *a, char *b) {
    int n = strlen(a);
    int m = strlen(b);
    int differences = 0;

    int len = (n < m) ? n : m;

    for (int i = 0; i < len; i++) {
        if (tolower((unsigned char)a[i]) !=
            tolower((unsigned char)b[i])) {
            differences++;
        }
    }

    differences += abs(n - m);

    return differences;
}

void searchMenuItem(MenuItem *head) {
    if (head == NULL) {
        printf("Menu is empty.\n");
        return;
    }

    char name[NAME_LEN];
    readLine("Enter food name to search: ", name, sizeof(name));

    if (name[0] == '\0') {
        printf("Food name cannot be empty.\n");
        return;
    }

    MenuItem *current = head;
    MenuItem *bestMatch = NULL;
    int minDifference = 4;

    // First, check for an exact match
    while (current != NULL) {
        if (sameName(current->name, name)) {
            printf("\nFood item found!\n");
            printf("Name: %s\n", current->name);
            printf("ID: %d\n", current->id);
            printf("Price: %.2f\n", current->price);
            printf("Stock: %d\n", current->stock);
            return;
        }

        current = current->next;
    }

    // Find the closest name
    current = head;

    while (current != NULL) {
        int difference = countDifferences(name, current->name);

        if (difference < minDifference) {
            minDifference = difference;
            bestMatch = current;
        }

        current = current->next;
    }

    if (bestMatch != NULL) {
        printf("\nFood item not found.\n");
        printf("Did you mean '%s'? (ID: %d)\n",
               bestMatch->name, bestMatch->id);

        printf("1. Yes\n");
        printf("0. No\n");

        int choice = readInt("Enter your choice: ");

        if (choice == 1) {
            printf("\nFood item found!\n");
            printf("Name: %s\n", bestMatch->name);
            printf("ID: %d\n", bestMatch->id);
            printf("Price: %.2f\n", bestMatch->price);
            printf("Stock: %d\n", bestMatch->stock);
        }
        else {
            printf("Search cancelled.\n");
        }
    }
    else {
        printf("\nNo matching food item found.\n");
    }
}

void updateStock(MenuItem *head) {
    displayMenu(head);

    int id = readInt("Enter food item ID: ");
    MenuItem *item = findMenuItem(head, id);

    if (item == NULL) {
        printf("Food item not found.\n");
        return;
    }

    printf("\nFood: %s | Current price: %.2f | Current quantity: %d\n",
           item->name, item->price, item->stock);

    printf("\n1. Add quantity\n");
    printf("2. Subtract quantity\n");  
    printf("3. Update quantity\n");
    printf("4. Update food price\n");

    int choice = readInt("Choose an option: ");

    int quantity; 

    switch (choice) {
        case 1:
            quantity = readInt("Enter quantity to add: ");

            if (quantity <= 0) {
                printf("Quantity must be greater than 0.\n");
                return;
            }

            item->stock += quantity;
            break;

        case 2:
            quantity = readInt("Enter quantity to subtract: ");

            if (quantity <= 0) {
                printf("Quantity must be greater than 0.\n");
                return;
            }

            if (quantity > item->stock) {
                printf("Cannot subtract more than the available stock.\n");
                return;
            }

            item->stock -= quantity;
            break;

        case 3:
            quantity = readInt("Enter the new available quantity: ");

            if (quantity < 0) {
                printf("Quantity cannot be negative.\n");
                return;
            }

            item->stock = quantity;
            break;

        case 4: {
            double newPrice = readDouble("Enter the new food price: ");
            item->price = newPrice;
            printf("\nPrice updated successfully!\n");
            printf("%s now costs %.2f.\n", item->name, item->price);
            return;
        }

        default:
            printf("Invalid choice.\n");
            return;
    }

    printf("\nStock updated successfully!\n");
    printf("%s now has %d item(s) remaining.\n",
           item->name, item->stock);
}

void deleteMenuItem(MenuItem **head) {
    if (*head == NULL) {
        printf("Menu is empty. Nothing to delete.\n");
        return;
    }

    displayMenu(*head);
    int id = readInt("Enter food item ID to delete: ");
    MenuItem *current = *head, *previous = NULL;
    while (current != NULL && current->id != id) {
        previous = current;
        current = current->next;
    }
    if (current == NULL) {
        printf("Food item not found.\n");
        return;
    }
    if (previous == NULL) *head = current->next;
    else previous->next = current->next;
    free(current);
    printf("Food item deleted successfully.\n");
}

void freeMenu(MenuItem *head) {
    while (head != NULL) {
        MenuItem *temp = head;
        head = head->next;
        free(temp);
    }
}

/* -------------------- ORDER-ITEM LINKED LIST -------------------- */

OrderItem *findOrderItem(OrderItem *head, int id) {
    while (head != NULL) {
        if (head->itemId == id) return head;
        head = head->next;
    }
    return NULL;
}

int addItemToOrder(Order *order, MenuItem *menuItem, int quantity) {
    OrderItem *line = findOrderItem(order->items, menuItem->id);
    if (line != NULL) {
        line->quantity += quantity;
        line->subtotal = line->quantity * line->unitPrice;
    } else {
        OrderItem *node = malloc(sizeof(OrderItem));
        if (node == NULL) {
            printf("Memory allocation failed.\n");
            return 0;
        }
        node->itemId = menuItem->id;
        snprintf(node->itemName, NAME_LEN, "%s", menuItem->name);
        node->quantity = quantity;
        node->unitPrice = menuItem->price;
        node->subtotal = menuItem->price * quantity;
        node->next = NULL;

        if (order->items == NULL) order->items = node;
        else {
            OrderItem *tail = order->items;
            while (tail->next != NULL) tail = tail->next;
            tail->next = node;
        }
    }
    order->total += menuItem->price * quantity;
    return 1;
}

void displayOrderItems(OrderItem *items) {
    printf("%-6s %-24s %8s %12s %12s\n",
           "ID", "Food", "Quantity", "Unit price", "Subtotal");
    while (items != NULL) {
        printf("%-6d %-24s %8d %12.2f %12.2f\n",
               items->itemId, items->itemName, items->quantity,
               items->unitPrice, items->subtotal);
        items = items->next;
    }
}

void freeOrderItems(OrderItem *items) {
    while (items != NULL) {
        OrderItem *temp = items;
        items = items->next;
        free(temp);
    }
}

/* -------------------- CIRCULAR QUEUE -------------------- */

void initializeQueue(OrderQueue *queue) {
    queue->front = 0;
    queue->rear = -1;
    queue->count = 0;
}
int isQueueFull(OrderQueue *queue) { return queue->count == MAX_ORDERS; }
int isQueueEmpty(OrderQueue *queue) { return queue->count == 0; }

int enqueue(OrderQueue *queue, Order order) {
    if (isQueueFull(queue)) return 0;
    queue->rear = (queue->rear + 1) % MAX_ORDERS;
    queue->data[queue->rear] = order;
    queue->count++;
    return 1;
}

int dequeue(OrderQueue *queue, Order *order) {
    if (isQueueEmpty(queue)) return 0;
    *order = queue->data[queue->front];
    queue->front = (queue->front + 1) % MAX_ORDERS;
    queue->count--;
    return 1;
}

/* -------------------- RECEIPT -------------------- */

void printReceipt(Order order) {
    printf("\n==================== ORDER RECEIPT ====================\n");
    printf("Token          : %d\n", order.orderId);
    printf("Order type     : %s\n", order.orderType);
    printf("Date           : %s\n", order.date);
    printf("Time           : %s\n", order.time);
    printf("Status         : %s\n", order.waiting ? "WAITING FOR STOCK" : "READY / RELEASED");
    printf("-------------------------------------------------------\n");
    displayOrderItems(order.items);
    printf("-------------------------------------------------------\n");
    printf("TOTAL COST     : %.2f\n", order.total);
    printf("=======================================================\n");
}

void restoreOrderStock(Order *order, MenuItem *menu) {
    for (OrderItem *line = order->items; line != NULL; line = line->next) {
        MenuItem *item = findMenuItem(menu, line->itemId);
        if (item != NULL) item->stock += line->quantity;
    }
}

int orderHasEnoughStock(Order *order, MenuItem *menu) {
    for (OrderItem *line = order->items; line != NULL; line = line->next) {
        MenuItem *item = findMenuItem(menu, line->itemId);
        if (item == NULL || item->stock < line->quantity)
            return 0;
    }
    return 1;
}

void deductOrderStock(Order *order, MenuItem *menu) {
    for (OrderItem *line = order->items; line != NULL; line = line->next) {
        MenuItem *item = findMenuItem(menu, line->itemId);
        if (item != NULL) item->stock -= line->quantity;
    }
}

int saveOrderToFile(Order order);



void placeOrder(OrderQueue *queue, OrderStack *stack,
                MenuItem *menu, int *nextOrderId) {
    int itemId, quantity;
    Order order = {0};

    if (menu == NULL) {
        printf("There are no food items in the menu.\n");
        return;
    }

    printf("\nOrder type:\n1. Dine-in\n2. Parcel\n");
    int typeChoice = readInt("Choose order type: ");

    if (typeChoice == 1)
        snprintf(order.orderType, sizeof(order.orderType), "Dine-in");
    else if (typeChoice == 2)
        snprintf(order.orderType, sizeof(order.orderType), "Parcel");
    else {
        printf("Invalid order type. Order cancelled.\n");
        return;
    }

    printf("\nEnter -1 as the item ID to cancel the order.\n");
    printf("Enter 0 as the item ID when you have finished adding food.\n");

    while (1) {
        /* Display stock after subtracting items already added to this order. */
        printf("\n-------------------------- FOOD MENU --------------------------\n");
        printf("%-6s %-24s %12s %12s\n", "ID", "Food", "Price", "Remaining");
        printf("----------------------------------------------------------------\n");

        for (MenuItem *m = menu; m != NULL; m = m->next) {
            int remaining = m->stock;
            OrderItem *p = order.items;

            while (p != NULL) {
                if (p->itemId == m->id)
                    remaining -= p->quantity;
                p = p->next;
            }

            printf("%-6d %-24s %12.2f %12d\n",
                   m->id, m->name, m->price, remaining);
        }

        printf("----------------------------------------------------------------\n");

        itemId = readInt("Enter food item ID (0 to finish, -1 to cancel): ");

        if (itemId == 0) break;

        if (itemId == -1) {
            freeOrderItems(order.items);
            printf("Order cancelled. No stock was deducted.\n");
            return;
        }

        MenuItem *item = findMenuItem(menu, itemId);

        if (item == NULL) {
            printf("Invalid food item ID.\n");
            continue;
        }

        OrderItem *existing = findOrderItem(order.items, item->id);
        int alreadyRequested = existing == NULL ? 0 : existing->quantity;
        int remaining = item->stock - alreadyRequested;

        printf("Available quantity of %s: %d\n", item->name, remaining);
        quantity = readInt("Enter quantity: ");

        if (quantity <= 0) {
            printf("Quantity must be greater than zero.\n");
            continue;
        }

        if (quantity > remaining) {
            printf("\nWARNING: Requested quantity exceeds available stock!\n");
            printf("%s: Requested %d, Available %d\n",
                   item->name, alreadyRequested + quantity, remaining);

            printf("\n1. Add only the available quantity (%d) and continue\n",
                   remaining > 0 ? remaining : 0);
            printf("2. Back\n");

            int stockChoice = readInt("Choose an option: ");

            if (stockChoice == 1) {
                if (remaining > 0) {
                    if (!addItemToOrder(&order, item, remaining)) {
                        freeOrderItems(order.items);
                        return;
                    }

                    printf("Added %d x %s. You can continue adding food.\n",
                           remaining, item->name);
                } else {
                    printf("No additional %s can be added.\n", item->name);
                }
            } else if (stockChoice == 2) {
                printf("Returning to food selection. No quantity was added.\n");
            } else {
                printf("Invalid choice. Returning to food selection.\n");
            }

            continue;
        }

        if (!addItemToOrder(&order, item, quantity)) {
            freeOrderItems(order.items);
            return;
        }

        printf("%d x %s added. Continue adding food or press 0 to finish.\n",
               quantity, item->name);
    }

    if (order.items == NULL) {
        printf("No items were added. Order cancelled.\n");
        return;
    }

    printf("\nWhat should happen to this order?\n");
    printf("1. Release the order now\n");
    printf("2. Add the order to the waiting queue\n");

    int releaseChoice = readInt("Choose an option: ");

    if (releaseChoice != 1 && releaseChoice != 2) {
        printf("Invalid choice. Order cancelled; no stock was deducted.\n");
        freeOrderItems(order.items);
        return;
    }

    order.orderId = *nextOrderId;

    getCurrentDateTime(order.date, sizeof(order.date),
                       order.time, sizeof(order.time));

    if (!orderHasEnoughStock(&order, menu)) {
        printf("Not enough stock. Order was not placed.\n");
        freeOrderItems(order.items);
        return;
    }

    if (releaseChoice == 1) {
        if (stack->top == MAX_ORDERS - 1) {
            printf("Completed-orders list is full. Cannot release this order.\n");
            freeOrderItems(order.items);
            return;
        }

        order.waiting = 0;
        deductOrderStock(&order, menu);

        if (!saveOrderToFile(order)) {
            restoreOrderStock(&order, menu);
            freeOrderItems(order.items);
            return;
        }

        stack->data[++stack->top] = order;

        printf("\nOrder #%d released immediately and added to completed orders.\n",
               order.orderId);

    } else {
        if (isQueueFull(queue)) {
            printf("Waiting queue is full. Cannot add this order.\n");
            freeOrderItems(order.items);
            return;
        }

        order.waiting = 1;

        if (!enqueue(queue, order)) {
            printf("Could not add the order to the waiting queue.\n");
            freeOrderItems(order.items);
            return;
        }

        deductOrderStock(&order, menu);

        printf("\nOrder #%d added to the waiting queue.\n", order.orderId);
        printf("Stock has been deducted successfully.\n");
    }

    (*nextOrderId)++;
    saveNextDailyToken(*nextOrderId);

    printReceipt(order);
}

/* -------------------- PENDING ORDERS -------------------- */

void displayPendingOrders(OrderQueue *queue) {
    if (isQueueEmpty(queue)) {
        printf("\nThere are no pending orders.\n");
        return;
    }
    printf("\n---------------- PENDING ORDERS (OLDEST FIRST) ----------------\n");
    for (int i = 0; i < queue->count; i++) {
        int index = (queue->front + i) % MAX_ORDERS;
        Order order = queue->data[index];
        printf("\nToken: %d | Type: %s | Date: %s | Time: %s\n",
               order.orderId, order.orderType, order.date, order.time);
        printf("Status: %s\n", order.waiting ? "WAITING FOR STOCK" : "READY TO SERVE");
        displayOrderItems(order.items);
        printf("Order total: %.2f\n", order.total);
        printf("---------------------------------------------------------------\n");
    }
}

/* -------------------- ORDER HISTORY FILE -------------------- */

int saveOrderToFile(Order order) {
    FILE *file = fopen(HISTORY_FILE, "a");
    if (file == NULL) {
        printf("Error: could not open %s for writing.\n", HISTORY_FILE);
        return 0;
    }

    fprintf(file, "=======================================================\n");
    fprintf(file, "Token          : %d\n", order.orderId);
    fprintf(file, "Order type     : %s\n", order.orderType);
    fprintf(file, "Date           : %s\n", order.date);
    fprintf(file, "Time           : %s\n", order.time);
    fprintf(file, "Items:\n");
    for (OrderItem *item = order.items; item != NULL; item = item->next) {
        fprintf(file, "  ID: %d | Food: %s | Quantity: %d | Unit price: %.2f | Subtotal: %.2f\n",
                item->itemId, item->itemName, item->quantity,
                item->unitPrice, item->subtotal);
    }
    fprintf(file, "Total cost     : %.2f\n", order.total);
    fprintf(file, "=======================================================\n\n");

    if (fclose(file) != 0) {
        printf("Error: could not finish writing to %s.\n", HISTORY_FILE);
        return 0;
    }
    return 1;
}

void displayPreviousOrders(void) {
    FILE *file = fopen(HISTORY_FILE, "r");
    char line[256];
    if (file == NULL) {
        printf("\nNo previous-order history found yet.\n");
        return;
    }
    printf("\n==================== PREVIOUS ORDERS ====================\n");
    if (fgets(line, sizeof(line), file) == NULL)
        printf("The order history file is empty.\n");
    else {
        do { fputs(line, stdout); }
        while (fgets(line, sizeof(line), file) != NULL);
    }
    printf("=========================================================\n");
    fclose(file);
}

/* -------------------- COMPLETED-ORDER STACK -------------------- */

void initializeStack(OrderStack *stack) { stack->top = -1; }
int isStackEmpty(OrderStack *stack) { return stack->top == -1; }


void releaseLastPendingOrder(OrderQueue *queue, OrderStack *stack,
                             MenuItem *menu) {
    if (isQueueEmpty(queue)) {
        printf("There are no pending orders to release.\n");
        return;
    }

    if (stack->top == MAX_ORDERS - 1) {
        printf("Completed-orders list is full. Cannot release an order.\n");
        return;
    }

    /* Get the newest pending order. */
    Order order = queue->data[queue->rear];

    order.waiting = 0;

    if (!saveOrderToFile(order)) {
        printf("Could not save order. It remains in the waiting queue.\n");
        return;
    }

    /* Remove the newest order from the circular queue. */
    queue->rear = (queue->rear - 1 + MAX_ORDERS) % MAX_ORDERS;
    queue->count--;

    if (queue->count == 0)
        queue->rear = (queue->front - 1 + MAX_ORDERS) % MAX_ORDERS;

    /* Move the order to the completed-orders stack. */
    stack->data[++stack->top] = order;

    printf("\nToken #%d released from the waiting queue.\n", order.orderId);
    printf("It is now in completed orders (option 9).\n");

    printReceipt(order);
}


void managePendingOrders(OrderQueue *queue, OrderStack *stack, MenuItem *menu) {
    displayPendingOrders(queue);
    if (isQueueEmpty(queue)) return;

    printf("\n1. Release the last pending order\n");
    printf("0. Back\n");
    int choice = readInt("Choose an option: ");

    if (choice == 1)
        releaseLastPendingOrder(queue, stack, menu);
    else if (choice != 0)
        printf("Invalid choice.\n");
}

void displayCompletedOrders(OrderStack *stack) {
    if (isStackEmpty(stack)) {
        printf("\nNo completed orders in this session.\n");
        return;
    }
    printf("\n------------- COMPLETED ORDERS (NEWEST FIRST) -------------\n");
    for (int i = stack->top; i >= 0; i--) {
        Order order = stack->data[i];
        printf("\nToken: %d | Type: %s\n", order.orderId, order.orderType);
        printf("Date: %s | Time: %s\n", order.date, order.time);
        displayOrderItems(order.items);
        printf("Order total: %.2f\n", order.total);
        printf("-----------------------------------------------------------\n");
    }
}

void showLastCompletedOrder(OrderStack *stack) {
    if (isStackEmpty(stack)) {
        printf("No completed orders in this session.\n");
        return;
    }
    printReceipt(stack->data[stack->top]);
}

/* -------------------- SALES REPORT -------------------- */

#define MAX_SALES_ITEMS 500

typedef struct {
    int id;
    char name[NAME_LEN];
    int quantity;
    double revenue;
} ItemSales;

typedef struct {
    int orders;
    int totalQuantity;
    double revenue;
    int itemCount;
    ItemSales items[MAX_SALES_ITEMS];
} SalesSummary;

typedef struct {
    time_t start;
    time_t end;       /* exclusive */
    const char *title;
} DateRange;

time_t parseOrderDate(const char *date) {
    int day, month, year;
    struct tm value = {0};
    if (sscanf(date, "%d-%d-%d", &day, &month, &year) != 3) return (time_t)-1;
    value.tm_mday = day;
    value.tm_mon = month - 1;
    value.tm_year = year - 1900;
    value.tm_isdst = -1;
    return mktime(&value);
}

void addItemSales(SalesSummary *summary, int id, const char *name,
                  int quantity, double subtotal) {
    int i;
    summary->totalQuantity += quantity;
    for (i = 0; i < summary->itemCount; i++) {
        if (summary->items[i].id == id) break;
    }
    if (i == summary->itemCount) {
        if (summary->itemCount == MAX_SALES_ITEMS) return;
        summary->items[i].id = id;
        snprintf(summary->items[i].name, NAME_LEN, "%s", name);
        summary->items[i].quantity = 0;
        summary->items[i].revenue = 0;
        summary->itemCount++;
    }
    summary->items[i].quantity += quantity;
    summary->items[i].revenue += subtotal;
}

int dateInRange(time_t date, DateRange range) {
    return date != (time_t)-1 && date >= range.start && date < range.end;
}

void summarizeSession(OrderStack *stack, DateRange range, SalesSummary *summary) {
    for (int i = 0; i <= stack->top; i++) {
        Order *order = &stack->data[i];
        if (!dateInRange(parseOrderDate(order->date), range)) continue;
        summary->orders++;
        summary->revenue += order->total;
        for (OrderItem *item = order->items; item != NULL; item = item->next)
            addItemSales(summary, item->itemId, item->itemName,
                         item->quantity, item->subtotal);
    }
}

/* Reads completed orders saved in the existing human-readable orders.txt. */
void summarizeHistory(DateRange range, SalesSummary *summary) {
    FILE *file = fopen(HISTORY_FILE, "r");
    char line[256], date[DATE_LEN] = "";
    time_t orderDate = (time_t)-1;
    int orderInRange = 0;

    if (file == NULL) return;
    while (fgets(line, sizeof(line), file) != NULL) {
        if (sscanf(line, "Date           : %19[^\n]", date) == 1) {
            orderDate = parseOrderDate(date);
            orderInRange = dateInRange(orderDate, range);
        } else {
            int id, quantity;
            char name[NAME_LEN];
            double unitPrice, subtotal, total;
            if (sscanf(line,
                "  ID: %d | Food: %49[^|] | Quantity: %d | Unit price: %lf | Subtotal: %lf",
                &id, name, &quantity, &unitPrice, &subtotal) == 5) {
                if (orderInRange) {
                    /* Remove leading/trailing spaces from the stored item name. */
                    char *begin = name;
                    while (isspace((unsigned char)*begin)) begin++;
                    char *last = begin + strlen(begin);
                    while (last > begin && isspace((unsigned char)last[-1])) *--last = '\0';
                    addItemSales(summary, id, begin, quantity, subtotal);
                }
            } else if (sscanf(line, "Total cost     : %lf", &total) == 1) {
                if (orderInRange) {
                    summary->orders++;
                    summary->revenue += total;
                }
                orderInRange = 0;
            }
        }
    }
    fclose(file);
}

void printSalesSummary(const char *title, SalesSummary *summary) {
    printf("\n================ %s ================\n", title);
    printf("Completed orders : %d\n", summary->orders);
    printf("Total revenue    : %.2f\n", summary->revenue);
    printf("Total items sold : %d\n", summary->totalQuantity);
    printf("\n--------------- ITEM-WISE SALES ---------------\n");
    if (summary->itemCount == 0) {
        printf("No item sales recorded for this period.\n");
    } else {
        printf("%-6s %-24s %10s %14s\n", "ID", "Food", "Qty sold", "Revenue");
        for (int i = 0; i < summary->itemCount; i++)
            printf("%-6d %-24s %10d %14.2f\n",
                   summary->items[i].id, summary->items[i].name,
                   summary->items[i].quantity, summary->items[i].revenue);
    }
    printf("------------------------------------------------\n");
}

DateRange getSpecificDateRange(void) {
    DateRange range;
    char date[DATE_LEN];

    printf("Enter date (DD-MM-YYYY): ");
    scanf("%19s", date);

    time_t selectedDate = parseOrderDate(date);

    if (selectedDate == (time_t)-1) {
        printf("Invalid date format or date.\n");
        range.start = -1;
        range.end = -1;
        range.title = "SPECIFIC DATE";
        return range;
    }

    struct tm day = *localtime(&selectedDate);
    day.tm_hour = 0;
    day.tm_min = 0;
    day.tm_sec = 0;
    day.tm_isdst = -1;

    range.start = mktime(&day);

    day.tm_mday++;
    range.end = mktime(&day);

    range.title = "SPECIFIC DATE";
    return range;
}

DateRange getTodayRange(const char *title) {
    time_t now = time(NULL);
    struct tm start = *localtime(&now);
    start.tm_hour = start.tm_min = start.tm_sec = 0;
    start.tm_isdst = -1;
    DateRange range;
    range.start = mktime(&start);
    range.end = now + 1;
    range.title = title;
    return range;
}

DateRange getPreviousWeekRange(void) {
    DateRange range;
    time_t now = time(NULL);
    struct tm saturday = *localtime(&now);

    saturday.tm_hour = 0;
    saturday.tm_min = 0;
    saturday.tm_sec = 0;
    saturday.tm_isdst = -1;

    /* Find the most recent Saturday. */
    int daysSinceSaturday = (saturday.tm_wday + 1) % 7;
    saturday.tm_mday -= daysSinceSaturday;

    range.end = mktime(&saturday);

    /* Previous Saturday. */
    saturday.tm_mday -= 7;
    range.start = mktime(&saturday);

    range.title = "PREVIOUS SATURDAY TO FRIDAY";
    return range;
}

DateRange getThisMonthRange(void) {
    DateRange range;
    time_t now = time(NULL);
    struct tm first = *localtime(&now);
    first.tm_mday = 1;
    first.tm_hour = first.tm_min = first.tm_sec = 0;
    first.tm_isdst = -1;
    range.start = mktime(&first);
    first.tm_mon++;
    range.end = mktime(&first);
    range.title = "THIS MONTH";
    return range;
}

DateRange getAllTimeRange(void) {
    DateRange range;
    range.start = 0;
    range.end = time(NULL) + 1;
    range.title = "ALL-TIME SALES";
    return range;
}

void showSalesReport(OrderStack *stack) {
    int choice;
    do {
        clearScreen();
        printf("\n=============== SALES REPORTS ===============\n");
        printf("1. Current session\n");
        printf("2. Today\n");
        printf("3. Previous week (Saturday-Friday)\n");
        printf("4. This month\n");
        printf("5. All time\n");
        printf("6. Specific date\n");
        printf("0. Back to main menu\n");
        printf("==============================================\n");
        choice = readInt("Choose a report: ");

        SalesSummary summary = {0};
        DateRange range;
        if (choice == 1) {
            range = getAllTimeRange();
            summarizeSession(stack, range, &summary);
            printSalesSummary("CURRENT SESSION", &summary);
        } else if (choice >= 2 && choice <= 6) {
            if (choice == 2)
                range = getTodayRange("TODAY");
            else if (choice == 3)
                range = getPreviousWeekRange();
            else if (choice == 4)
                range = getThisMonthRange();
            else if (choice == 5)
                range = getAllTimeRange();
            else
                range = getSpecificDateRange();

            if (range.start != (time_t)-1 && range.end != (time_t)-1) {
                summarizeHistory(range, &summary);
                printSalesSummary(range.title, &summary);
                printf("Source: completed orders saved in %s\n", HISTORY_FILE);
            }
        } else if (choice != 0) {
            printf("Invalid choice. Please try again.\n");
        }

        if (choice != 0)
            pauseScreen();

    } while (choice != 0);
}

/* -------------------- MEMORY CLEANUP -------------------- */

void freeQueueOrders(OrderQueue *queue) {
    for (int i = 0; i < queue->count; i++) {
        int index = (queue->front + i) % MAX_ORDERS;
        freeOrderItems(queue->data[index].items);
        queue->data[index].items = NULL;
    }
}

void freeStackOrders(OrderStack *stack) {
    for (int i = 0; i <= stack->top; i++) {
        freeOrderItems(stack->data[i].items);
        stack->data[i].items = NULL;
    }
}

/* -------------------- MAIN -------------------- */

int main(void) {
    MenuItem *menu = NULL, *tail = NULL;
    OrderQueue pendingOrders;
    OrderStack completedOrders;
    int nextMenuId = 1, nextOrderId = loadNextDailyToken();
    char managerPass[PASS_LEN] = "", employeePass[PASS_LEN] = "";
    char role[16];
    int choice, running = 1;

    if (!loadPasswords(managerPass, employeePass))
        return 1;

    initializeQueue(&pendingOrders);
    initializeStack(&completedOrders);

    MenuItem *item = createMenuItem(nextMenuId++, "Burger", 250.00, 20);
    if (item != NULL) menu = tail = item;

    item = createMenuItem(nextMenuId++, "Pizza", 550.00, 15);
    if (item != NULL) {
        if (tail == NULL) menu = item;
        else tail->next = item;
        tail = item;
    }

    item = createMenuItem(nextMenuId++, "Pasta", 350.00, 12);
    if (item != NULL) {
        if (tail == NULL) menu = item;
        else tail->next = item;
        tail = item;
    }

    while (running) {
        int loginChoice;
        clearScreen();
        printf("\n=================================================\n");
        printf("           RESTAURANT MANAGEMENT SYSTEM\n");
        printf("=================================================\n");
        printf("1. Manager Login\n");
        printf("2. Employee Login\n");
        printf("3. Change Password (Manager Only)\n");
        printf("0. Exit Program\n");
        printf("=================================================\n");
        loginChoice = readInt("Enter your choice: ");

        if (loginChoice == 0) {
            printf("Thank you for using the Restaurant Management System!\n");
            running = 0;
            break;
        }

        if (loginChoice == 3) {
            printf("\nManager authentication is required to change passwords.\n");
            if (login("manager", managerPass))
                changePasswords(managerPass, employeePass);
            else
                printf("Manager authentication failed. Passwords were not changed.\n");
            pauseScreen();
            continue;
        }

        if (loginChoice != 1 && loginChoice != 2) {
            printf("Invalid choice. Please select 1, 2, 3, or 0.\n");
            pauseScreen();
            continue;
        }

        if (loginChoice == 1) {
            strcpy(role, "manager");
            if (!login("manager", managerPass)) {
                printf("Too many failed attempts. Returning to login menu.\n");
                pauseScreen();
                continue;
            }
        } else {
            strcpy(role, "employee");
            if (!login("employee", employeePass)) {
                printf("Too many failed attempts. Returning to login menu.\n");
                pauseScreen();
                continue;
            }
        }

        do {
            clearScreen();
            printf("\n=================================================\n");
            printf("           RESTAURANT MANAGEMENT SYSTEM\n");
            printf("                 Logged in: %s\n", role);
            printf("=================================================\n");
            printf("1. Display food menu and remaining stock\n");
            printf("2. Add a food item\n");
            printf("3. Search for a food item\n");
            printf("4. Update food price / quantity / stock\n");
            printf("5. Delete a food item\n");
            printf("6. Place an order (daily token)\n");
            printf("7. Pending orders / release last pending order\n");
            printf("8. Log out\n");
            printf("9. Display completed orders (this session)\n");
            printf("10. Show the last completed order / receipt\n");
            printf("11. Display previous orders from text file\n");
            printf("12. Sales reports (Manager authorization required)\n");
            printf("0. Exit program\n");
            printf("=================================================\n");

            choice = readInt("Enter your choice: ");
            switch (choice) {
                case 1: displayMenu(menu); break;
                case 2: addMenuItem(&menu, &nextMenuId); break;
                case 3: searchMenuItem(menu); break;
                case 4: updateStock(menu); break;
                case 5: deleteMenuItem(&menu); break;
                case 6: placeOrder(&pendingOrders, &completedOrders, menu, &nextOrderId); break;
                case 7: managePendingOrders(&pendingOrders, &completedOrders, menu); break;
                case 8: printf("Logging out...\n"); break;
                case 9: displayCompletedOrders(&completedOrders); break;
                case 10: showLastCompletedOrder(&completedOrders); break;
                case 11: displayPreviousOrders(); break;
                case 12:
                    if (strcmp(role, "manager") == 0) {
                        showSalesReport(&completedOrders);
                    } else {
                        printf("\nSales reports are restricted to the manager.\n");
                        printf("Manager authorization is required.\n");
                        if (login("manager", managerPass))
                            showSalesReport(&completedOrders);
                        else
                            printf("Manager authentication failed. Sales report access denied.\n");
                    }
                    break;
                case 0:
                    printf("Thank you for using the Restaurant Management System!\n");
                    running = 0;
                    break;
                default: printf("Invalid choice. Please try again.\n");
            }

            if (choice != 0 && choice != 8)
                pauseScreen();

        } while (choice != 0 && choice != 8 && running);
    }

    freeQueueOrders(&pendingOrders);
    freeStackOrders(&completedOrders);
    freeMenu(menu);
    return 0;
}
