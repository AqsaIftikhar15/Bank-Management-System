#include "../include/atm.h"

// Verify PIN
int verifyPin(Account *acc) {
    int attempts = 3;
    char pin[5];
    while (attempts > 0) {
        printf("Enter 4-digit PIN: ");
        scanf("%4s", pin);
        if (strcmp(pin, acc->pin) == 0) {
            printf("✓ PIN verified successfully!\n");
            return 1;
        } else {
            attempts--;
            printf("✗ Wrong PIN! Attempts left: %d\n", attempts);
        }
    }
    printf("❌ Maximum attempts exceeded. Card blocked.\n");
    return 0;
}

// Withdraw money
void withdraw(Account *acc, double amount) {
    if (amount <= 0) {
        printf("❌ Invalid amount!\n");
        return;
    }
    if (amount > acc->balance) {
        printf("❌ Insufficient balance!\n");
        return;
    }

    acc->balance -= amount;
    printf("✓ Withdrawal successful! New balance: %.2f\n", acc->balance);

    saveTransaction(*acc, "WITHDRAW", amount);
    saveAccount(*acc);
}

// Deposit money
void deposit(Account *acc, double amount) {
    if (amount <= 0) {
        printf("❌ Invalid amount!\n");
        return;
    }

    acc->balance += amount;
    printf("✓ Deposit successful! New balance: %.2f\n", acc->balance);

    saveTransaction(*acc, "DEPOSIT", amount);
    saveAccount(*acc);
}

// View balance
void viewBalance(Account acc) {
    printf("\n===== ACCOUNT INFO =====\n");
    printf("Account Holder : %s\n", acc.customerName);
    printf("Account Number : %d\n", acc.accountNumber);
    printf("Current Balance: %.2f\n", acc.balance);
    printf("========================\n\n");
}

// Load account from text file
Account loadAccount(int accountNumber) {
    Account acc;
    acc.accountNumber = -1;

    FILE *file = fopen("data/accounts.txt", "r");
    if (!file) {
        printf("❌ Accounts file not found!\n");
        return acc;
    }

    int accNum;
    char name[50], pin[5];
    double balance;

    while (fscanf(file, "%d,%49[^,],%4[^,],%lf\n", &accNum, name, pin, &balance) == 4) {
        if (accNum == accountNumber) {
            acc.accountNumber = accNum;
            strcpy(acc.customerName, name);
            strcpy(acc.pin, pin);
            acc.balance = balance;
            break;
        }
    }

    fclose(file);
    return acc;
}

// Save account to text file
void saveAccount(Account acc) {
    // Load all accounts
    FILE *file = fopen("data/accounts.txt", "r");
    Account accounts[100]; // max 100 accounts
    int count = 0;
    int locked = 0;

    if (file) {
        while (fscanf(file, "%d,%49[^,],%4[^,],%lf,%d", &accounts[count].accountNumber,
                      accounts[count].customerName, accounts[count].pin,
                      &accounts[count].balance, &locked) >= 4) {
            count++;
        }
        fclose(file);
    }

    // Update or add
    int found = 0;
    for (int i = 0; i < count; i++) {
        if (accounts[i].accountNumber == acc.accountNumber) {
            accounts[i] = acc;
            found = 1;
            break;
        }
    }
    if (!found) accounts[count++] = acc;

    // Rewrite file
    file = fopen("data/accounts.txt", "w");
    if (!file) {
        printf("❌ Error saving accounts!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        fprintf(file, "%d,%s,%s,%.2f,%d\n", accounts[i].accountNumber,
                accounts[i].customerName, accounts[i].pin, accounts[i].balance, accounts[i].isLocked);
    }
    fclose(file);
}

// Save transaction
void saveTransaction(Account acc, char type[], double amount) {
    FILE *file = fopen("data/transactions.txt", "a");
    if (!file) {
        printf("❌ Error opening transactions file!\n");
        return;
    }

    time_t now = time(NULL);
    struct tm *tinfo = localtime(&now);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tinfo);

    fprintf(file, "%d,%s,%.2f,%.2f,%s\n",
            acc.accountNumber, type, amount, acc.balance, timestamp);

    fclose(file);
}

// View transaction history
void viewTransactionHistory(int accountNumber) {
    FILE *file = fopen("data/transactions.txt", "r");
    if (!file) {
        printf("❌ No transaction history found!\n");
        return;
    }

    char line[200];
    int found = 0;
    printf("\n===== TRANSACTION HISTORY =====\n");
    printf("Type       | Amount     | Balance    | Timestamp\n");
    printf("-----------------------------------------------\n");

    while (fgets(line, sizeof(line), file)) {
        int accNum;
        char type[10];
        double amount, balance;
        char timestamp[20];

        sscanf(line, "%d,%9[^,],%lf,%lf,%19[^\n]", &accNum, type, &amount, &balance, timestamp);

        if (accNum == accountNumber) {
            printf("%-10s | %-10.2f | %-10.2f | %s\n", type, amount, balance, timestamp);
            found = 1;
        }
    }

    if (!found) printf("No transactions found.\n");

    fclose(file);
}

// Display main menu
void displayMainMenu() {
    printf("\n===== ATM MAIN MENU =====\n");
    printf("1. Withdraw Cash\n");
    printf("2. Deposit Cash\n");
    printf("3. Check Balance\n");
    printf("4. View Transaction History\n");
    printf("5. Exit\n");
    printf("=========================\n");
    printf("Select option (1-5): ");
}