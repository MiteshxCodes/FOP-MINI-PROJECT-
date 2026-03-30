/* 
   final_enterprise_bank_partial.c
   MY written portion with detailed explanations

   Compiled using:
   gcc -o bank final_enterprise_bank_partial.c
*/

#include <stdio.h>   // for input/output (printf, scanf)
#include <stdlib.h>  // for general utilities (rand, exit)
#include <string.h>  // for string handling (strcpy, strlen)
#include <math.h>    // for mathematical operations (not used yet here)
#include <time.h>    // for time-based random seed

// ---------------- CONSTANTS ----------------

// Maximum number of accounts
#define MAX 300

// File name where data will be stored
#define FILE_NAME "bank.dat"

// Simple encryption key (used to hide balance)
#define KEY 54321.0f

// Maximum number of transactions stored
#define MAX_TRANS 300

// Max PIN attempts before locking account
#define MAX_PIN_TRIES 3

// Interest rate for savings account
#define SAVINGS_INTEREST 4.0f

// Minimum balance required
#define MIN_BALANCE 1000.0f

// Admin password
#define ADMIN_PASS 1234

// ---------------- STRUCTURE ----------------

// Structure = user-defined data type
// This represents ONE bank account
struct Account {
    int accNo;                  // Account number
    char name[50];              // Customer name
    char accountType[20];       // Type (Savings)

    int pin;                    // Security PIN

    float balance;              // Stored in encrypted form

    // Debit card details
    char debitCard[32];
    int cvv;
    int expiryYear;
    int cardBlocked;

    // Transaction history
    char history[MAX_TRANS][200];
    int transCount;

    int isLocked;               // Account lock status
};

// Array of accounts (acts like database)
struct Account bank[MAX];

// Total number of accounts currently
int totalAccounts = 0;


// ---------------- FILE HANDLING ----------------

// Save all data into file (binary mode)
void saveToFile() {
    FILE *fp = fopen(FILE_NAME, "wb");

    if (!fp) {
        printf("Warning: could not open data file for saving.\n");
        return;
    }

    // Write number of accounts
    fwrite(&totalAccounts, sizeof(int), 1, fp);

    // Write entire account array
    fwrite(bank, sizeof(struct Account), totalAccounts, fp);

    fclose(fp);
}


// Load data from file
void loadFromFile() {
    FILE *fp = fopen(FILE_NAME, "rb");

    if (!fp) {
        totalAccounts = 0;  // No file exists yet
        return;
    }

    // Read total accounts
    if (fread(&totalAccounts, sizeof(int), 1, fp) != 1) {
        totalAccounts = 0;
        fclose(fp);
        return;
    }

    // Safety check (avoid corrupted data)
    if (totalAccounts < 0 || totalAccounts > MAX) {
        totalAccounts = 0;
        fclose(fp);
        return;
    }

    // Read accounts data
    if (fread(bank, sizeof(struct Account), totalAccounts, fp) != (size_t)totalAccounts) {
        totalAccounts = 0;
    }

    fclose(fp);
}


// ---------------- ENCRYPTION ----------------

// Adds a key to hide real balance
float encrypt(float val) {
    return val + KEY;
}

// Removes key to get actual balance
float decrypt(float val) {
    return val - KEY;
}


// ---------------- UTILITY FUNCTIONS ----------------

// Find account index using account number
int findAccount(int accNo) {
    for (int i = 0; i < totalAccounts; ++i) {
        if (bank[i].accNo == accNo)
            return i;
    }
    return -1; // not found
}


// Add transaction history
void addHistory(int idx, const char *msg) {

    if (idx < 0 || idx >= totalAccounts)
        return;

    // If space available → add normally
    if (bank[idx].transCount < MAX_TRANS) {
        strncpy(bank[idx].history[bank[idx].transCount], msg, 199);
        bank[idx].history[bank[idx].transCount][199] = '\0';
        bank[idx].transCount++;
    }
    else {
        // If full → shift and overwrite oldest
        for (int j = 1; j < MAX_TRANS; ++j)
            strncpy(bank[idx].history[j - 1], bank[idx].history[j], 200);

        strncpy(bank[idx].history[MAX_TRANS - 1], msg, 199);
        bank[idx].history[MAX_TRANS - 1][199] = '\0';
    }
}


// ---------------- OTP SYSTEM ----------------

// Generate random 6-digit OTP
int generateOTP() {
    return rand() % 900000 + 100000;
}


// Simulate OTP verification
int verifyOTP_simulation() {

    int otp = generateOTP();
    int entered;

    printf("\n--- OTP (simulation) ---\n");
    printf("OTP Sent: %06d\n", otp);

    printf("Enter OTP: ");
    if (scanf("%d", &entered) != 1) {
        while (getchar() != '\n');
        return 0;
    }

    if (entered != otp) {
        printf("Incorrect OTP!\n");
        return 0;
    }

    return 1;
}


// ---------------- DEBIT CARD GENERATION ----------------

void generateDebitCard(struct Account *a) {

    // Random 16-digit card number
    int p1 = rand() % 1000;
    int p2 = rand() % 10000;
    int p3 = rand() % 10000;
    int p4 = rand() % 10000;

    snprintf(a->debitCard, sizeof(a->debitCard),
             "5%03d%04d%04d%04d", p1, p2, p3, p4);

    a->cvv = rand() % 900 + 100;
    a->expiryYear = 2028 + rand() % 8;
    a->cardBlocked = 0;
}


// ---------------- INTEREST SYSTEM ----------------

void autoCreditInterest(int idx) {

    if (strcmp(bank[idx].accountType, "Savings") != 0)
        return;

    float bal = decrypt(bank[idx].balance);

    if (bal <= 0.0f)
        return;

    float interest = bal * (SAVINGS_INTEREST / 100.0f);

    bal += interest;

    bank[idx].balance = encrypt(bal);

    char msg[200];
    sprintf(msg, "Interest credited: %.2f", interest);

    addHistory(idx, msg);

    saveToFile();
}


// ---------------- ACCOUNT CREATION ----------------

void createAccount() {

    if (totalAccounts >= MAX) {
        printf("Bank storage full!\n");
        return;
    }

    struct Account a;

    a.transCount = 0;
    a.isLocked = 0;

    printf("\n--- Create Account ---\n");

    printf("Enter Account Number: ");
    scanf("%d", &a.accNo);

    // Check duplicate
    if (findAccount(a.accNo) != -1) {
        printf("Account already exists!\n");
        return;
    }

    printf("Enter Name: ");
    while (getchar() != '\n');
    fgets(a.name, sizeof(a.name), stdin);

    // Remove newline
    size_t L = strlen(a.name);
    if (L && a.name[L - 1] == '\n')
        a.name[L - 1] = '\0';

    strcpy(a.accountType, "Savings");

    printf("Set PIN: ");
    scanf("%d", &a.pin);

    a.balance = encrypt(0.0f);

    generateDebitCard(&a);

    // Add to bank
    bank[totalAccounts++] = a;

    saveToFile();

    printf("Account created successfully!\n");
}
//Examples of what Code Does
/* Example 1: Creating Account

Input:

Enter Account Number: 101
Enter Name: Mitesh
Set PIN: 1234

Output:

Account created successfully!
Example 2: OTP Verification
OTP Sent: 483921
Enter OTP: 483921

✔ Access granted

Wrong OTP
OTP Sent: 829341
Enter OTP: 111111

Output:

Incorrect OTP!
Example 3: Interest Calculation

If balance = ₹10000

Interest credited: 400

New balance:

₹10400
Example 4: Debit Card Generated
Card Number: 5123456789012345
CVV: 456
Expiry: 2032
*/

/*THIS IS THE PART OF CODE THAT I HAVE WRITTEN, I HAVE MENTIONED IN COMMENTS THAT
WHICH CODE IS USED FOR WHICH PURPOSE AND WHAT IT DOES , I HOPE YOU LIKE IT 
THANKYOU*/

