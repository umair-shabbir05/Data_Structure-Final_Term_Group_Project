/*
 * ======================================================================
 *   RESTOQUEUE - Smart Restaurant Management System (Terminal based)
 * ======================================================================
 * 
 *   Subject: Data Structures (Theory and Lab)
 *   University: Air University Islamabad, E9 Islamabad (Main Campus)
 *   Section: BS-AI-III-A (Fall 2025)
 * 
 * ------------------------------------------------------------------------
 * 
 * Group Members:
 *   1. Umair Shabbir (2502027)
 *   2. Zain Ali Haider (2502035)
 *   3. Sayyed AbuBakkar (2502039)
 *   4. Musa Khan (2502067)
 * 
 * ------------------------------------------------------------------------
 * 
 *  DATA STRUCTURES USED (and where):
 *    1. Queue (linked list)   -> class OrderQueue
 *         Items of one order wait in a line (First In, First Out) until
 *         the receipt is printed.
 *    2. Binary Search Tree    -> class Menu
 *         The food menu is stored in alphabetical order. Insert, search,
 *         delete and display are all done with RECURSION.
 *    3. Doubly Linked List    -> class CustomerList
 *         All registered customers. Can insert/delete at head, tail or
 *         by name, and can be displayed from head or from tail.
 *    4. Array + Bubble Sort   -> CustomerList::displaySorted()
 *         Customers are copied into an array and sorted by name or by
 *         the money they have spent.
 *
 *  OTHER TOPICS: OOP (classes, private data, public functions),
 *                recursion, file handling.
 * 
* ------------------------------------------------------------------------
 *
 *  FILES:
 *    The program creates these files by itself in its own folder:
 *      Receipt.txt            - every receipt of the current run
 *      Customerdetails.txt    - customer report (saved when you exit)
 *      Fooditem-details.txt   - menu + earnings report (saved on exit)
 *
 * ------------------------------------------------------------------------
 * 
 *  LOGIN INFO FOR TESTING:
 *    Manager password : Umair05
 *    Customer example : username Usman , password Usman932
 *
 * ======================================================================
 */

#include <iostream>   // cin, cout
#include <fstream>    // ofstream (writing to files)
#include <sstream>    // ostringstream (to build the receipt text)
#include <string>     // string
#include <cstdlib>    // rand, srand, exit
#include <ctime>      // time (used to start the random generator)
#include <cctype>     // isupper, isdigit

using namespace std;

// Password that the manager must type to open the Manager Menu
const string MANAGER_PASSWORD = "Umair05";


/* ======================================================================
 *  SMALL INPUT HELPER FUNCTIONS
 *  These make sure the program does not crash or loop forever when the
 *  user types a wrong kind of input (for example letters instead of a
 *  number).
 * ====================================================================== */

// Called when the input stream is closed (for example Ctrl+Z / Ctrl+D).
// Without this the program could repeat the same question forever.
void exitInputClosed() {
    cout << "\nInput closed. Exiting program.\n";
    exit(0);
}

// Reads ONE whole number. Keeps asking until the user types a valid number.
int readInt(const string& prompt) {
    int value;
    cout << prompt;
    while (!(cin >> value)) {            // cin >> value fails if user typed letters
        if (cin.eof()) exitInputClosed();
        cin.clear();                     // clear the error flag
        cin.ignore(1000, '\n');          // throw away the wrong input
        cout << "Invalid input! Please enter a number: ";
    }
    cin.ignore(1000, '\n');              // throw away anything left on this line
    return value;
}

// Reads ONE word (no spaces), e.g. username, password, food name.
string readWord(const string& prompt) {
    string word;
    cout << prompt;
    if (!(cin >> word)) exitInputClosed();
    cin.ignore(1000, '\n');              // throw away anything left on this line
    return word;
}

// Reads a FULL line (spaces allowed), e.g. a home address.
// Keeps asking if the user just presses Enter.
string readLine(const string& prompt) {
    string text;
    do {
        cout << prompt;
        if (!getline(cin, text)) exitInputClosed();
    } while (text.empty());
    return text;
}


/* ======================================================================
 *  PART 1 : QUEUE  (implemented with a singly linked list)
 *  Used to hold the food items of ONE order.
 *  enqueue = add at the back, dequeue = remove from the front.
 * ====================================================================== */

// One food item inside an order
struct OrderItem {
    string foodName;
    int price;       // price of ONE piece
    int quantity;    // how many pieces
};

// One box (node) of the queue's linked list
struct QueueNode {
    OrderItem data;
    QueueNode* next;
};

class OrderQueue {
private:
    QueueNode* front;   // first item (will leave the queue first)
    QueueNode* rear;    // last item  (newest item)

public:
    // Constructor: a new queue starts empty
    OrderQueue() {
        front = NULL;
        rear = NULL;
    }

    // Destructor: free all remaining nodes so no memory is wasted
    ~OrderQueue() {
        while (!isEmpty()) {
            dequeue();
        }
    }

    // Returns true if there is nothing in the queue
    bool isEmpty() const {
        return front == NULL;
    }

    // Add an item at the REAR (back) of the queue
    void enqueue(const OrderItem& item) {
        QueueNode* node = new QueueNode;
        node->data = item;
        node->next = NULL;

        if (rear == NULL) {          // queue was empty: node is both front and rear
            front = node;
            rear = node;
        } else {                     // otherwise link it after the current rear
            rear->next = node;
            rear = node;
        }
    }

    // Remove and return the item at the FRONT of the queue.
    // IMPORTANT: always check isEmpty() before calling this.
    OrderItem dequeue() {
        OrderItem item = front->data;   // save the data to return it
        QueueNode* oldFront = front;
        front = front->next;            // move front one step forward
        if (front == NULL) {            // queue became empty
            rear = NULL;
        }
        delete oldFront;                // free the removed node
        return item;
    }
};


/* ======================================================================
 *  PART 2 : BINARY SEARCH TREE  (the food menu)
 *  Food names are the "keys". Smaller names go LEFT, bigger names go
 *  RIGHT, so an inorder traversal prints the menu alphabetically.
 * ====================================================================== */

// One node of the tree = one food item
struct MenuNode {
    string name;
    int price;
    int earned;          // total money this item has earned so far
    MenuNode* left;
    MenuNode* right;

    MenuNode(const string& n, int p) {
        name = n;
        price = p;
        earned = 0;
        left = NULL;
        right = NULL;
    }
};

class Menu {
private:
    MenuNode* root;      // top of the tree

    // ---- Recursive helper functions (they work on one node at a time) ----

    // Insert a food item into the tree below 'node'.
    // 'added' becomes true only if a new node was really created.
    MenuNode* insertNode(MenuNode* node, const string& name, int price, bool& added) {
        if (node == NULL) {                 // found the empty place -> create node
            added = true;
            return new MenuNode(name, price);
        }
        if (name < node->name) {            // smaller name -> go left
            node->left = insertNode(node->left, name, price, added);
        } else if (name > node->name) {     // bigger name -> go right
            node->right = insertNode(node->right, name, price, added);
        }
        // if the name is equal it is a duplicate, so we do nothing
        return node;
    }

    // Search for a food name below 'node'. Returns NULL if not found.
    MenuNode* searchNode(MenuNode* node, const string& name) const {
        if (node == NULL) return NULL;                    // not found
        if (name == node->name) return node;              // found it
        if (name < node->name) return searchNode(node->left, name);
        return searchNode(node->right, name);
    }

    // Smallest node of a tree = keep going left
    MenuNode* findMin(MenuNode* node) const {
        while (node->left != NULL) {
            node = node->left;
        }
        return node;
    }

    // Delete a food item from the tree below 'node'.
    // Returns the new root of this (sub)tree.
    MenuNode* removeNode(MenuNode* node, const string& name) {
        if (node == NULL) return NULL;

        if (name < node->name) {
            node->left = removeNode(node->left, name);
        } else if (name > node->name) {
            node->right = removeNode(node->right, name);
        } else {
            // We found the node to delete. Three cases:

            // Case 1 and 2: zero children or only a right child
            if (node->left == NULL) {
                MenuNode* rightChild = node->right;
                delete node;
                return rightChild;
            }
            // Case 2: only a left child
            if (node->right == NULL) {
                MenuNode* leftChild = node->left;
                delete node;
                return leftChild;
            }
            // Case 3: two children
            // Replace this node's data with its inorder successor
            // (smallest node of the right side), then delete that successor.
            MenuNode* successor = findMin(node->right);
            string successorName = successor->name;   // copy name before deleting
            node->name = successor->name;
            node->price = successor->price;
            node->earned = successor->earned;
            node->right = removeNode(node->right, successorName);
        }
        return node;
    }

    // Inorder traversal (Left, Node, Right) -> alphabetical order. Prints name and price.
    void showNode(MenuNode* node, ostream& out) const {
        if (node == NULL) return;
        showNode(node->left, out);
        out << "* " << node->name << "  -  Rs. " << node->price << "\n";
        showNode(node->right, out);
    }

    // Inorder traversal that prints name, price and the money earned
    void showEarningsNode(MenuNode* node, ostream& out) const {
        if (node == NULL) return;
        showEarningsNode(node->left, out);
        out << "* " << node->name << "  |  Price: Rs. " << node->price
            << "  |  Earned: Rs. " << node->earned << "\n";
        showEarningsNode(node->right, out);
    }

    // Postorder traversal (Left, Right, Node) to free the whole tree safely
    void destroyTree(MenuNode* node) {
        if (node == NULL) return;
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }

public:
    Menu() {
        root = NULL;
    }

    ~Menu() {
        destroyTree(root);
    }

    bool isEmpty() const {
        return root == NULL;
    }

    // Add a food item. Returns false if the food name already exists.
    bool addItem(const string& name, int price) {
        bool added = false;
        root = insertNode(root, name, price, added);
        return added;
    }

    // Find a food item by exact name. Returns NULL if it does not exist.
    MenuNode* findItem(const string& name) const {
        return searchNode(root, name);
    }

    // Delete a food item. Returns false if it was not on the menu.
    bool removeItem(const string& name) {
        if (findItem(name) == NULL) return false;
        root = removeNode(root, name);
        return true;
    }

    // Print the menu. 'out' can be cout (screen) or a file.
    void show(ostream& out) const {
        showNode(root, out);
    }

    // Print the menu with earnings of each item
    void showEarnings(ostream& out) const {
        showEarningsNode(root, out);
    }
};


/* ======================================================================
 *  PART 3 : DOUBLY LINKED LIST  (all customers)
 *  Every Customer box knows the box before it (prev) and after it (next).
 * ====================================================================== */

// One customer = one node of the list
class Customer {
private:
    string username;
    string password;     // stored as plain text to keep the project simple
    string email;
    string address;
    int totalSpent;      // total money this customer has spent in the restaurant

public:
    Customer* next;      // pointer to the next customer
    Customer* prev;      // pointer to the previous customer

    Customer(const string& u, const string& p, const string& e,
             const string& a, int spent) {
        username = u;
        password = p;
        email = e;
        address = a;
        totalSpent = spent;
        next = NULL;
        prev = NULL;
    }

    // ---- getters (read private data) ----
    string getUsername() const { return username; }
    string getEmail() const { return email; }
    string getAddress() const { return address; }
    int getTotalSpent() const { return totalSpent; }

    // ---- setters (change private data) ----
    void setUsername(const string& u) { username = u; }
    void setPassword(const string& p) { password = p; }
    void setEmail(const string& e) { email = e; }
    void setAddress(const string& a) { address = a; }
    void addToTotal(int amount) { totalSpent += amount; }

    // Returns true if the given password is correct
    bool checkPassword(const string& p) const {
        return password == p;
    }

    // Print customer details (password is NOT printed, for safety).
    // 'out' can be cout or a file.
    void print(ostream& out) const {
        out << "Name         : " << username << "\n";
        out << "Email        : " << email << "\n";
        out << "Address      : " << address << "\n";
        out << "Total spent  : Rs. " << totalSpent << "\n";
    }
};

class CustomerList {
private:
    Customer* head;      // first customer
    Customer* tail;      // last customer

    // Remove ANY node from the list (head, tail, middle or the only node).
    // Idea: connect the node before it with the node after it, then delete it.
    void removeNode(Customer* node) {
        if (node == NULL) return;

        // Fix the link coming from the left side
        if (node->prev != NULL) {
            node->prev->next = node->next;   // middle/tail node
        } else {
            head = node->next;               // node was the head
        }

        // Fix the link coming from the right side
        if (node->next != NULL) {
            node->next->prev = node->prev;   // middle/head node
        } else {
            tail = node->prev;               // node was the tail
        }

        delete node;
    }

public:
    CustomerList() {
        head = NULL;
        tail = NULL;
    }

    // Destructor: delete every node one by one
    ~CustomerList() {
        while (head != NULL) {
            removeNode(head);
        }
    }

    bool isEmpty() const {
        return head == NULL;
    }

    // Insert a new customer at the HEAD (front) of the list
    void pushFront(const string& u, const string& p, const string& e,
                   const string& a, int spent = 0) {
        Customer* node = new Customer(u, p, e, a, spent);
        if (head == NULL) {          // list was empty
            head = node;
            tail = node;
        } else {
            node->next = head;       // new node points to old head
            head->prev = node;       // old head points back to new node
            head = node;             // new node becomes the head
        }
    }

    // Insert a new customer at the TAIL (end) of the list
    void pushBack(const string& u, const string& p, const string& e,
                  const string& a, int spent = 0) {
        Customer* node = new Customer(u, p, e, a, spent);
        if (tail == NULL) {          // list was empty
            head = node;
            tail = node;
        } else {
            tail->next = node;       // old tail points to new node
            node->prev = tail;       // new node points back to old tail
            tail = node;             // new node becomes the tail
        }
    }

    // Delete the first customer. Returns false if the list is empty.
    bool popFront() {
        if (head == NULL) return false;
        removeNode(head);
        return true;
    }

    // Delete the last customer. Returns false if the list is empty.
    bool popBack() {
        if (tail == NULL) return false;
        removeNode(tail);
        return true;
    }

    // Find a customer by username (linear search). Returns NULL if not found.
    Customer* findByName(const string& name) const {
        Customer* current = head;
        while (current != NULL) {
            if (current->getUsername() == name) {
                return current;
            }
            current = current->next;
        }
        return NULL;
    }

    // Delete the customer with the given username. Returns false if not found.
    bool removeByName(const string& name) {
        Customer* found = findByName(name);
        if (found == NULL) return false;
        removeNode(found);
        return true;
    }

    // Count how many customers are in the list
    int size() const {
        int count = 0;
        Customer* current = head;
        while (current != NULL) {
            count++;
            current = current->next;
        }
        return count;
    }

    // Print all customers, walking from head to tail using 'next'
    void displayFromHead(ostream& out) const {
        if (head == NULL) {
            out << "No customers exist yet.\n";
            return;
        }
        int number = 1;
        Customer* current = head;
        while (current != NULL) {
            out << "Customer " << number << "\n";
            current->print(out);
            out << "\n";
            number++;
            current = current->next;
        }
    }

    // Print all customers, walking from tail to head using 'prev'
    void displayFromTail(ostream& out) const {
        if (tail == NULL) {
            out << "No customers exist yet.\n";
            return;
        }
        int number = 1;
        Customer* current = tail;
        while (current != NULL) {
            out << "Customer " << number << "\n";
            current->print(out);
            out << "\n";
            number++;
            current = current->prev;
        }
    }

    // Print customers in ascending order.
    // byName = true  -> sorted by username (A to Z)
    // byName = false -> sorted by total money spent (small to big)
    // The list itself is NOT changed; we sort a copy of the pointers in an array.
    void displaySorted(ostream& out, bool byName) const {
        int n = size();
        if (n == 0) {
            out << "No customers exist yet.\n";
            return;
        }

        // Step 1: copy pointers of all customers into an array
        Customer** arr = new Customer*[n];
        Customer* current = head;
        for (int i = 0; i < n; i++) {
            arr[i] = current;
            current = current->next;
        }

        // Step 2: Bubble Sort the array
        for (int pass = 0; pass < n - 1; pass++) {
            for (int j = 0; j < n - 1 - pass; j++) {
                bool needSwap;
                if (byName) {
                    needSwap = arr[j]->getUsername() > arr[j + 1]->getUsername();
                } else {
                    needSwap = arr[j]->getTotalSpent() > arr[j + 1]->getTotalSpent();
                }
                if (needSwap) {
                    Customer* temp = arr[j];
                    arr[j] = arr[j + 1];
                    arr[j + 1] = temp;
                }
            }
        }

        // Step 3: print the sorted array
        for (int i = 0; i < n; i++) {
            out << "Customer " << (i + 1) << "\n";
            arr[i]->print(out);
            out << "\n";
        }

        delete[] arr;    // free the temporary array
    }
};


/* ======================================================================
 *  PART 4 : THE MAIN SYSTEM CLASS
 *  Connects everything: customers (linked list), menu (BST) and
 *  orders (queue). Contains all the menus the user sees on screen.
 * ====================================================================== */
class RestoQueue {
private:
    CustomerList customers;   // all registered customers
    Menu menu;                // food menu (BST)
    int companySum;           // total money earned by the restaurant
    int receiptNumber;        // number printed on the next receipt

    // Put some starting customers and food items so the program can be tested at once
    void loadDefaultData() {
        // Customers: username, password, email, address, total spent
        customers.pushBack("Zain", "Zain25", "2502035@students.au.edu.pk", "Islamabad", 999);
        customers.pushBack("SayyedAbuBakkar", "Abubakkar9", "hussainabubakkar407@gmail.com", "Swabi", 700);
        customers.pushBack("Musa", "Musa12", "musakhan45473@gmail.com", "Swat", 1200);
        customers.pushBack("Test-ID-B", "Test34", "TestB@.edu.pk", "-", 400);
        customers.pushBack("Test-ID-C", "Test56", "TestC@nu.edu.pk", "-", 9999);
        customers.pushBack("Test-ID-D", "Test78", "TestD@nu.edu.pk", "-", 100);

        // Food items: name, price
        menu.addItem("Biryani", 150);
        menu.addItem("Burger", 200);
        menu.addItem("Chow-mein", 500);
        menu.addItem("Noodle-Soup", 290);
        menu.addItem("Fried-Rice", 650);
        menu.addItem("Wonton", 675);
        menu.addItem("Manchurian", 700);
        menu.addItem("Chilli-Chicken", 999);
        menu.addItem("Spaghetti", 895);
        menu.addItem("Dumplings", 750);
        menu.addItem("Nihari", 600);
        menu.addItem("Chicken-Karahi", 890);
        menu.addItem("Haleem", 250);
        menu.addItem("Cheese-Burger", 250);
        menu.addItem("Drink-Small", 60);
        menu.addItem("Drink-Large", 200);
        menu.addItem("Icecream", 150);
        menu.addItem("Chocolate-Cake", 500);
    }

    // Keeps asking until the user types a username that nobody else uses
    string readNewUsername() {
        while (true) {
            string name = readWord("Enter username: ");
            if (customers.findByName(name) == NULL) {
                return name;
            }
            cout << "That username is already taken. Please try another one.\n";
        }
    }

    // Keeps asking until the password has at least 1 uppercase letter and 1 digit
    string readNewPassword() {
        while (true) {
            string password = readWord("Enter password (at least 1 uppercase letter and 1 number): ");
            bool hasUpper = false;
            bool hasDigit = false;
            for (int i = 0; i < (int)password.length(); i++) {
                if (isupper((unsigned char)password[i])) hasUpper = true;
                if (isdigit((unsigned char)password[i])) hasDigit = true;
            }
            if (hasUpper && hasDigit) {
                return password;
            }
            cout << "Weak password! It needs at least one uppercase letter AND one number.\n";
        }
    }

    // ------------------------------------------------------------------
    //  SIGN UP
    // ------------------------------------------------------------------
    void signUp() {
        cout << "\n--- SIGN UP ---\n";
        string name = readNewUsername();
        string password = readNewPassword();
        string email = readWord("Enter email: ");
        string address = readLine("Enter home address: ");

        customers.pushBack(name, password, email, address);   // add at the tail
        cout << "Account created successfully! You can now log in.\n";
    }

    // ------------------------------------------------------------------
    //  LOGIN  (3 password attempts allowed)
    // ------------------------------------------------------------------
    void login() {
        cout << "\n--- LOGIN ---\n";
        if (customers.isEmpty()) {
            cout << "No customers exist yet. Please sign up first.\n";
            return;
        }

        string name = readWord("Username: ");
        Customer* user = customers.findByName(name);
        if (user == NULL) {
            cout << "Username doesn't exist.\n";
            return;
        }

        int attempts = 0;
        while (attempts < 3) {
            string password = readWord("Password: ");
            if (user->checkPassword(password)) {
                customerMenu(user);          // correct -> open customer menu
                return;
            }
            attempts++;
            cout << "Incorrect password (" << attempts << "/3).\n";
        }
        cout << "Too many wrong attempts. Login cancelled.\n";
    }

    // ------------------------------------------------------------------
    //  CUSTOMER MENU (after a successful login)
    // ------------------------------------------------------------------
    void customerMenu(Customer* user) {
        int option = 0;
        while (option != 7) {
            cout << "\nWelcome " << user->getUsername() << "! What would you like to do?\n"
                 << "1. Order Food\n"
                 << "2. Change Username\n"
                 << "3. Change Password\n"
                 << "4. Change Email\n"
                 << "5. Change Address\n"
                 << "6. View my details\n"
                 << "7. Logout\n";
            option = readInt("Enter your choice: ");

            switch (option) {
                case 1:
                    orderFood(user);
                    break;
                case 2:
                    user->setUsername(readNewUsername());
                    cout << "Username changed.\n";
                    break;
                case 3:
                    user->setPassword(readNewPassword());
                    cout << "Password changed.\n";
                    break;
                case 4:
                    user->setEmail(readWord("Enter new email: "));
                    cout << "Email changed.\n";
                    break;
                case 5:
                    user->setAddress(readLine("Enter new address: "));
                    cout << "Address changed.\n";
                    break;
                case 6:
                    cout << "\n--- My Details ---\n";
                    user->print(cout);
                    break;
                case 7:
                    cout << "Logging out...\n";
                    break;
                default:
                    cout << "Invalid choice, please try again.\n";
            }
        }
    }

    // ------------------------------------------------------------------
    //  ORDER FOOD  (this is where the QUEUE is used)
    //  1. Customer picks items  -> each item is enqueued
    //  2. At the end we dequeue the items one by one to print the receipt
    // ------------------------------------------------------------------
    void orderFood(Customer* user) {
        if (menu.isEmpty()) {
            cout << "Sorry, the menu is empty right now.\n";
            return;
        }

        OrderQueue order;        // a fresh empty queue for this order
        int another;

        do {
            cout << "\n----- MENU -----\n";
            menu.show(cout);

            string foodName = readWord("Type the food name exactly as shown (capital letters matter): ");
            MenuNode* item = menu.findItem(foodName);      // BST search

            if (item == NULL) {
                cout << "Sorry, this item doesn't exist.\n";
            } else {
                int quantity = readInt("Enter the quantity: ");
                if (quantity <= 0) {
                    cout << "Quantity must be at least 1.\n";
                } else {
                    // Put the item at the back of the queue
                    OrderItem oi;
                    oi.foodName = item->name;
                    oi.price = item->price;
                    oi.quantity = quantity;
                    order.enqueue(oi);

                    item->earned += item->price * quantity;   // update earnings of this food
                    cout << "Added! Cost of this item: Rs. " << item->price * quantity << "\n";
                }
            }
            another = readInt("Order another item? (1 = yes, 0 = no): ");
        } while (another == 1);

        // Nothing was ordered -> no receipt
        if (order.isEmpty()) {
            cout << "No items were ordered.\n";
            return;
        }

        // ---- Build the receipt text. We dequeue items in the SAME order they were added (FIFO) ----
        string drivers[5] = {"John", "Fatima", "Usman", "Asuka", "Akai"};
        string driver = drivers[rand() % 5];       // pick a random delivery driver

        ostringstream receipt;                     // works like cout but stores text in memory
        receipt << "\n=============== RECEIPT #" << receiptNumber << " ===============\n";
        receipt << "Customer : " << user->getUsername() << "\n";
        receipt << "Address  : " << user->getAddress() << "\n";
        receipt << "----------------------------------------\n";

        int total = 0;
        while (!order.isEmpty()) {
            OrderItem it = order.dequeue();        // take the front item out of the queue
            int cost = it.price * it.quantity;
            receipt << it.foodName << " x" << it.quantity << "   Rs. " << cost << "\n";
            total += cost;
        }

        receipt << "----------------------------------------\n";
        receipt << "Total Bill: Rs. " << total << "\n";
        receipt << "Your food will arrive in 30 minutes with our driver " << driver << ".\n";
        receipt << "============= Have a good meal! ==============\n";

        // Show the receipt on screen AND save it in Receipt.txt (append at the end of file)
        cout << receipt.str();
        ofstream file("Receipt.txt", ios::app);
        file << receipt.str();

        // Update the totals
        companySum += total;
        user->addToTotal(total);
        receiptNumber++;
    }

    // ------------------------------------------------------------------
    //  MANAGER MENU
    // ------------------------------------------------------------------
    void managerMenu() {
        // --- Password check (3 attempts) ---
        int attempts = 0;
        bool allowed = false;
        while (attempts < 3 && !allowed) {
            string input = readWord("Enter the Manager password: ");
            if (input == MANAGER_PASSWORD) {
                allowed = true;
            } else {
                attempts++;
                cout << "Incorrect password (" << attempts << "/3).\n";
            }
        }
        if (!allowed) {
            cout << "Manager menu locked.\n";
            return;
        }

        // --- Menu loop ---
        int choice = 0;
        while (choice != 15) {
            cout << "\n========== MANAGER MENU ==========\n"
                 << " 1. Insert a customer at the head\n"
                 << " 2. Insert a customer at the tail\n"
                 << " 3. View company total earnings\n"
                 << " 4. View customers from head\n"
                 << " 5. View customers from tail\n"
                 << " 6. View customers sorted by name (A-Z)\n"
                 << " 7. View customers sorted by money spent\n"
                 << " 8. Delete the first customer (head)\n"
                 << " 9. Delete the last customer (tail)\n"
                 << "10. Delete a customer by name\n"
                 << "11. View the food menu\n"
                 << "12. Delete a food item\n"
                 << "13. Insert a food item\n"
                 << "14. View food earnings\n"
                 << "15. Back to main menu\n";
            choice = readInt("Enter your choice: ");

            switch (choice) {
                case 1:
                case 2: {
                    // Cases 1 and 2 are almost the same, only the position differs
                    string name = readNewUsername();
                    string password = readNewPassword();
                    string email = readWord("Enter email: ");
                    string address = readLine("Enter address: ");
                    int spent = readInt("Enter money already spent by this customer: ");
                    if (spent < 0) spent = 0;

                    if (choice == 1) {
                        customers.pushFront(name, password, email, address, spent);
                        cout << "Customer inserted at the head.\n";
                    } else {
                        customers.pushBack(name, password, email, address, spent);
                        cout << "Customer inserted at the tail.\n";
                    }
                    break;
                }
                case 3:
                    cout << "\nCompany total earnings: Rs. " << companySum << "\n";
                    break;
                case 4:
                    cout << "\n--- Customers (from head) ---\n";
                    customers.displayFromHead(cout);
                    break;
                case 5:
                    cout << "\n--- Customers (from tail) ---\n";
                    customers.displayFromTail(cout);
                    break;
                case 6:
                    cout << "\n--- Customers sorted by name ---\n";
                    customers.displaySorted(cout, true);
                    break;
                case 7:
                    cout << "\n--- Customers sorted by money spent ---\n";
                    customers.displaySorted(cout, false);
                    break;
                case 8:
                    if (customers.popFront()) cout << "First customer deleted.\n";
                    else cout << "The customer list is empty.\n";
                    break;
                case 9:
                    if (customers.popBack()) cout << "Last customer deleted.\n";
                    else cout << "The customer list is empty.\n";
                    break;
                case 10: {
                    string name = readWord("Enter the username to delete: ");
                    if (customers.removeByName(name)) cout << "Customer deleted.\n";
                    else cout << "No customer with that username.\n";
                    break;
                }
                case 11:
                    cout << "\n----- MENU -----\n";
                    menu.show(cout);
                    break;
                case 12: {
                    cout << "\n----- MENU -----\n";
                    menu.show(cout);
                    string name = readWord("Enter the food name to delete: ");
                    if (menu.removeItem(name)) cout << "Food item deleted.\n";
                    else cout << "That food item does not exist.\n";
                    break;
                }
                case 13: {
                    string name = readWord("Enter the new food name (use - instead of spaces): ");
                    int price = readInt("Enter the price: ");
                    if (price <= 0) {
                        cout << "Price must be greater than 0.\n";
                    } else if (menu.addItem(name, price)) {
                        cout << "Food item added.\n";
                    } else {
                        cout << "This food item already exists.\n";
                    }
                    break;
                }
                case 14:
                    cout << "\n--- Food earnings ---\n";
                    menu.showEarnings(cout);
                    break;
                case 15:
                    cout << "Going back to the main menu...\n";
                    break;
                default:
                    cout << "Invalid choice, please try again.\n";
            }
        }
    }

    // ------------------------------------------------------------------
    //  SAVE REPORTS TO FILES (called once when the program exits)
    // ------------------------------------------------------------------
    void saveReports() {
        // Opening an ofstream creates the file if it does not exist
        // and overwrites the old content if it does.
        ofstream customerFile("Customerdetails.txt");
        customerFile << "===== Customers (from head) =====\n\n";
        customers.displayFromHead(customerFile);
        customerFile << "===== Customers sorted by money spent (ascending) =====\n\n";
        customers.displaySorted(customerFile, false);

        ofstream foodFile("Fooditem-details.txt");
        foodFile << "===== Food items and earnings =====\n\n";
        menu.showEarnings(foodFile);
        foodFile << "\nCompany total earnings: Rs. " << companySum << "\n";

        cout << "Reports saved in Customerdetails.txt and Fooditem-details.txt\n";
    }

public:
    // Constructor: set starting values, clear old receipts, load default data
    RestoQueue() {
        companySum = 0;
        receiptNumber = 1;

        ofstream clearReceipts("Receipt.txt");   // creates an empty Receipt.txt for this run
        loadDefaultData();
    }

    // Main menu loop of the whole program
    void run() {
        int choice = 0;
        while (choice != 4) {
            cout << "\n=======================================\n"
                 << "        WELCOME TO RESTOQUEUE\n"
                 << "=======================================\n"
                 << "1. Manager Menu\n"
                 << "2. Sign up\n"
                 << "3. Login\n"
                 << "4. Exit\n";
            choice = readInt("Enter your choice: ");

            switch (choice) {
                case 1:
                    managerMenu();
                    break;
                case 2:
                    signUp();
                    break;
                case 3:
                    login();
                    break;
                case 4:
                    cout << "Exiting the program. Goodbye!\n";
                    break;
                default:
                    cout << "Invalid choice, please try again.\n";
            }
        }
        saveReports();   // write the report files before closing
    }
};


/* ======================================================================
 *  MAIN
 * ====================================================================== */
int main() {
    srand((unsigned int)time(NULL));   // start the random generator (used to pick the driver)

    RestoQueue app;                    // create the whole system
    app.run();                         // start the program

    return 0;
}