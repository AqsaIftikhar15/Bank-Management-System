// atm.h - Header file for ATM project
// This file contains all structures and function declarations
// Every source file (atm.c, main.c) will include this.

#ifndef ATM_H   // Include guard: prevents double inclusion
#define ATM_H

#include <stdio.h>   // for printf, scanf, FILE operations
#include <stdlib.h>  // for malloc, free
#include <string.h>  // for string operations like strcpy, strcmp
#include <time.h>    // for timestamps in transactions

// =======================
// CONSTANTS
// =======================
#define MAX_NAME 50    // Maximum characters in customer's name
#define MAX_PIN 5      // 4-digit PIN + null terminator
#define MAX_TYPE 20    // Transaction type string length ("DEPOSIT", "WITHDRAW", etc.)

// =======================
// STRUCTURES (Objects)
// =======================

// Account structure simulates a "class" in C
typedef struct {
    int accountNumber;             // Unique account number
    char customerName[MAX_NAME];   // Customer full name
    char pin[MAX_PIN];             // 4-digit PIN as string
    double balance;                // Current balance
    int isLocked;                  // 0 = unlocked, 1 = locked
} Account;

// Transaction structure stores a single transaction record
typedef struct {
    int accountNumber;             // Account associated with transaction
    char type[MAX_TYPE];           // "DEPOSIT" or "WITHDRAW" etc.
    double amount;                 // Amount deposited/withdrawn
    double balanceAfter;           // Balance after this transaction
    char timestamp[30];            // Date/Time of transaction
} Transaction;

// =======================
// FUNCTION DECLARATIONS
// =======================

// =======================
// Core ATM Operations
// =======================

// Verify PIN. Returns 1 if correct, 0 if wrong/locked
int verifyPin(Account *acc);

// Withdraw money from account
void withdraw(Account *acc, double amount);

// Deposit money to account
void deposit(Account *acc, double amount);

// Transfer money from sender to receiver
void transferMoney(Account *sender, Account *receiver, double amount);

// Fast cash withdrawal
void fastCash(Account *acc, double amount);

// Change account PIN
void changePin(Account *acc, char newPin[]);

// Lock account (after 3 wrong PIN attempts)
void lockAccount(Account *acc);

// View balance
void viewBalance(Account acc);

// Display main menu
void displayMainMenu();

// =======================
// File Handling Functions
// =======================

// Save account info to file (accounts.txt)
void saveAccount(Account acc);

// Load account info from file using account number
Account loadAccount(int accountNumber);

// Save transaction history to file (transactions.txt)
void saveTransaction(Account acc, char type[], double amount);

// Display transaction history for a given account number
void viewTransactionHistory(int accountNumber);

#endif  // ATM_H

