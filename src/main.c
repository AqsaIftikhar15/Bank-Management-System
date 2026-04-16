// main.c - HTTP Web Server for ATM System using Windows Sockets
#include "../include/atm.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT "8080"
#define UI_DIR "ui"
#define BUFFER_SIZE 4096

// Global account data
Account* accounts = NULL;
int accountCount = 0;

// Load all accounts from file
void loadAllAccounts() {
    FILE *file = fopen("data/accounts.txt", "r");
    if (!file) {
        printf("Accounts file not found!\n");
        return;
    }

    char line[200];
    accountCount = 0;
    while (fgets(line, sizeof(line), file)) {
        accountCount++;
    }
    rewind(file);

    accounts = (Account*)malloc(accountCount * sizeof(Account));
    int i = 0;
    while (fgets(line, sizeof(line), file)) {
        int accNum, locked;
        char name[50], pin[5];
        double balance;
        if (sscanf(line, "%d,%49[^,],%4[^,],%lf,%d", &accNum, name, pin, &balance, &locked) >= 4) {
            accounts[i].accountNumber = accNum;
            strcpy(accounts[i].customerName, name);
            strcpy(accounts[i].pin, pin);
            accounts[i].balance = balance;
            accounts[i].isLocked = locked;
            printf("DEBUG: Loaded account %d, name=%s, pin=%s, bal=%.2f, locked=%d\n",
                   accNum, name, pin, balance, locked);
            i++;
        }
    }
    accountCount = i;
    fclose(file);
    printf("Loaded %d accounts\n", accountCount);
}

// Find account by number
Account* findAccount(int accountNumber) {
    for (int i = 0; i < accountCount; i++) {
        if (accounts[i].accountNumber == accountNumber) {
            return &accounts[i];
        }
    }
    return NULL;
}

// Send HTTP response
void sendResponse(SOCKET client, const char *content, int status, const char *statusText, const char *contentType) {
    char header[1024];
    int contentLen = strlen(content);

    sprintf(header,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Connection: close\r\n"
        "\r\n",
        status, statusText, contentType, contentLen);

    send(client, header, strlen(header), 0);
    if (contentLen > 0) {
        send(client, content, contentLen, 0);
    }
}

// Send JSON response
void sendJSON(SOCKET client, int status, const char *json) {
    sendResponse(client, json, status, "OK", "application/json");
}

// Read POST body
int readBody(SOCKET client, char *buffer, int maxLen) {
    // Set receive timeout (3 seconds)
    DWORD timeout = 3000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    char header[BUFFER_SIZE];
    int n = recv(client, header, BUFFER_SIZE - 1, 0);
    if (n <= 0) return 0;
    header[n] = '\0';

    // Find Content-Length
    int contentLen = 0;
    char *cl = strstr(header, "Content-Length:");
    if (cl) {
        sscanf(cl + 15, "%d", &contentLen);
    }

    // Find body start (\r\n\r\n)
    char *bodyStart = strstr(header, "\r\n\r\n");
    if (!bodyStart) return 0;
    bodyStart += 4;

    // Calculate how much body data we already received
    int bodyInHeader = n - (bodyStart - header);

    // Copy what we have
    int copyLen = bodyInHeader < maxLen - 1 ? bodyInHeader : maxLen - 1;
    strncpy(buffer, bodyStart, copyLen);
    buffer[copyLen] = '\0';

    // Read remaining body if needed
    int remaining = contentLen - bodyInHeader;
    while (remaining > 0 && strlen(buffer) < (size_t)maxLen - 1) {
        int r = recv(client, buffer + strlen(buffer), remaining, 0);
        if (r <= 0) break;
        remaining -= r;
    }

    return strlen(buffer);
}

// Simple JSON parsers
int getJSONInt(const char *json, const char *key) {
    char search[100];
    sprintf(search, "\"%s\":", key);
    char *p = strstr(json, search);
    if (!p) return 0;
    p += strlen(search);
    while (*p == ' ') p++;
    return atoi(p);
}

double getJSONDouble(const char *json, const char *key) {
    char search[100];
    sprintf(search, "\"%s\":", key);
    char *p = strstr(json, search);
    if (!p) return 0;
    p += strlen(search);
    while (*p == ' ') p++;
    return atof(p);
}

char* getJSONString(const char *json, const char *key) {
    static char value[100];
    char search[100];
    sprintf(search, "\"%s\":\"", key);
    char *p = strstr(json, search);
    if (!p) {
        sprintf(search, "\"%s\":", key);
        p = strstr(json, search);
        if (!p) return NULL;
        p += strlen(search);
        while (*p == ' ' || *p == ':' || *p == '"') p++;
    } else {
        p += strlen(search);
    }
    char *end = strchr(p, '"');
    if (!end) return NULL;
    int len = end - p;
    if (len >= sizeof(value)) len = sizeof(value) - 1;
    strncpy(value, p, len);
    value[len] = '\0';
    return value;
}

// Serve static file
void serveFile(SOCKET client, const char *path) {
    char fullPath[BUFFER_SIZE];
    char ext[20] = "";
    const char *mime = "text/html";
    const char *filename = path;

    if (path[0] == '/') filename++;
    if (strlen(filename) == 0 || strcmp(filename, "/") == 0) {
        filename = "index.html";
    }

    sprintf(fullPath, "%s/%s", UI_DIR, filename);

    char *dot = strrchr(fullPath, '.');
    if (dot) {
        strncpy(ext, dot + 1, sizeof(ext) - 1);
        if (strcmp(ext, "css") == 0) mime = "text/css";
        else if (strcmp(ext, "js") == 0) mime = "application/javascript";
        else if (strcmp(ext, "html") == 0) mime = "text/html";
    }

    FILE *file = fopen(fullPath, "rb");
    if (!file) {
        sendResponse(client, "404 Not Found", 404, "Not Found", "text/plain");
        return;
    }

    fseek(file, 0, SEEK_END);
    long fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    char *content = (char *)malloc(fsize + 1);
    fread(content, 1, fsize, file);
    content[fsize] = '\0';
    fclose(file);

    sendResponse(client, content, 200, "OK", mime);
    free(content);
}

// Handle API request
void handleAPI(SOCKET client, const char *method, const char *uri, const char *body) {
    char response[4096];

    // Login
    if (strcmp(uri, "/api/login") == 0 && strcmp(method, "POST") == 0) {
        printf("DEBUG: body = '%s'\n", body);
        int accNum = getJSONInt(body, "accountNumber");
        char *pin = getJSONString(body, "pin");

        printf("DEBUG Login: accNum=%d, pin=%s\n", accNum, pin ? pin : "NULL");

        Account *acc = findAccount(accNum);
        if (!acc) {
            printf("DEBUG: Account %d not found\n", accNum);
            sendJSON(client, 404, "{\"success\":false,\"message\":\"Account not found\"}");
            return;
        }
        printf("DEBUG: Found account %d, locked=%d, pin=%s, name=%s\n", 
               acc->accountNumber, acc->isLocked, acc->pin, acc->customerName);
        if (acc->isLocked) {
            sendJSON(client, 403, "{\"success\":false,\"message\":\"Account is locked\"}");
            return;
        }
        if (!pin || strcmp(pin, acc->pin) != 0) {
            sendJSON(client, 401, "{\"success\":false,\"message\":\"Invalid PIN\"}");
            return;
        }

        printf("DEBUG LOGIN: Returning name='%s' for acc=%d\n", acc->customerName, acc->accountNumber);
        sprintf(response,
            "{\"success\":true,\"message\":\"Login successful\",\"user\":{"
            "\"accountNumber\":%d,"
            "\"customerName\":\"%s\","
            "\"balance\":%.2f}}",
            acc->accountNumber, acc->customerName, acc->balance);
        sendJSON(client, 200, response);
        return;
    }

    // Register new account
    if (strcmp(uri, "/api/register") == 0 && strcmp(method, "POST") == 0) {
        char nameBuf[100] = {0};
        char *name = getJSONString(body, "customerName");
        if (name) strncpy(nameBuf, name, sizeof(nameBuf) - 1);
        char *pin = getJSONString(body, "pin");
        double initialBalance = getJSONDouble(body, "initialBalance");

        printf("DEBUG REGISTER: body='%s'\n", body);
        printf("DEBUG REGISTER: name='%s', pin='%s', balance=%.2f\n", 
               nameBuf, pin ? pin : "NULL", initialBalance);

        if (strlen(nameBuf) == 0) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"Name is required\"}");
            return;
        }
        if (!pin || strlen(pin) != 4) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"PIN must be 4 digits\"}");
            return;
        }
        if (initialBalance < 0) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"Initial balance cannot be negative\"}");
            return;
        }

        // Generate new account number (find max + 1)
        int newAccNum = 1001;
        if (accountCount > 0) {
            int maxAcc = 0;
            for (int i = 0; i < accountCount; i++) {
                if (accounts[i].accountNumber > maxAcc) {
                    maxAcc = accounts[i].accountNumber;
                }
            }
            newAccNum = maxAcc + 1;
        }

        // Create new account
        Account newAcc;
        newAcc.accountNumber = newAccNum;
        strncpy(newAcc.customerName, nameBuf, MAX_NAME - 1);
        newAcc.customerName[MAX_NAME - 1] = '\0';
        strncpy(newAcc.pin, pin, MAX_PIN - 1);
        newAcc.pin[MAX_PIN - 1] = '\0';
        newAcc.balance = initialBalance;
        newAcc.isLocked = 0;

        printf("DEBUG REGISTER: newAcc.name='%s', pin='%s', accNum=%d\n",
               newAcc.customerName, newAcc.pin, newAcc.accountNumber);

        // Add to memory
        accounts = (Account*)realloc(accounts, (accountCount + 1) * sizeof(Account));
        accounts[accountCount] = newAcc;
        accountCount++;

        // Save to file
        saveAccount(newAcc);

        sprintf(response,
            "{\"success\":true,\"message\":\"Account created successfully\",\"user\":{"
            "\"accountNumber\":%d,"
            "\"customerName\":\"%s\","
            "\"balance\":%.2f}}",
            newAcc.accountNumber, newAcc.customerName, newAcc.balance);
        sendJSON(client, 200, response);
        return;
    }

    // Withdraw
    if (strcmp(uri, "/api/withdraw") == 0 && strcmp(method, "POST") == 0) {
        int accNum = getJSONInt(body, "accountNumber");
        double amount = getJSONDouble(body, "amount");

        Account *acc = findAccount(accNum);
        if (!acc) {
            sendJSON(client, 404, "{\"success\":false,\"message\":\"Account not found\"}");
            return;
        }
        if (amount <= 0) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"Invalid amount\"}");
            return;
        }
        if (amount > acc->balance) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"Insufficient balance\"}");
            return;
        }

        acc->balance -= amount;
        saveAccount(*acc);
        saveTransaction(*acc, "WITHDRAW", amount);

        sprintf(response,
            "{\"success\":true,\"message\":\"Withdrawal successful\",\"user\":{"
            "\"accountNumber\":%d,"
            "\"customerName\":\"%s\","
            "\"balance\":%.2f}}",
            acc->accountNumber, acc->customerName, acc->balance);
        sendJSON(client, 200, response);
        return;
    }

    // Deposit
    if (strcmp(uri, "/api/deposit") == 0 && strcmp(method, "POST") == 0) {
        int accNum = getJSONInt(body, "accountNumber");
        double amount = getJSONDouble(body, "amount");

        Account *acc = findAccount(accNum);
        if (!acc) {
            sendJSON(client, 404, "{\"success\":false,\"message\":\"Account not found\"}");
            return;
        }
        if (amount <= 0) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"Invalid amount\"}");
            return;
        }

        acc->balance += amount;
        saveAccount(*acc);
        saveTransaction(*acc, "DEPOSIT", amount);

        sprintf(response,
            "{\"success\":true,\"message\":\"Deposit successful\",\"user\":{"
            "\"accountNumber\":%d,"
            "\"customerName\":\"%s\","
            "\"balance\":%.2f}}",
            acc->accountNumber, acc->customerName, acc->balance);
        sendJSON(client, 200, response);
        return;
    }

    // Transfer
    if (strcmp(uri, "/api/transfer") == 0 && strcmp(method, "POST") == 0) {
        int fromAcc = getJSONInt(body, "fromAccount");
        int toAcc = getJSONInt(body, "toAccount");
        double amount = getJSONDouble(body, "amount");

        Account *sender = findAccount(fromAcc);
        Account *receiver = findAccount(toAcc);
        if (!sender || !receiver) {
            sendJSON(client, 404, "{\"success\":false,\"message\":\"Account not found\"}");
            return;
        }
        if (amount <= 0) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"Invalid amount\"}");
            return;
        }
        if (amount > sender->balance) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"Insufficient balance\"}");
            return;
        }

        sender->balance -= amount;
        receiver->balance += amount;
        saveAccount(*sender);
        saveAccount(*receiver);
        saveTransaction(*sender, "TRANSFER", amount);

        sprintf(response,
            "{\"success\":true,\"message\":\"Transfer successful\",\"user\":{"
            "\"accountNumber\":%d,"
            "\"customerName\":\"%s\","
            "\"balance\":%.2f}}",
            sender->accountNumber, sender->customerName, sender->balance);
        sendJSON(client, 200, response);
        return;
    }

    // Change PIN
    if (strcmp(uri, "/api/changepin") == 0 && strcmp(method, "POST") == 0) {
        int accNum = getJSONInt(body, "accountNumber");

        // Copy into separate buffers to avoid static buffer overwrite
        char oldPinBuf[10] = {0};
        char newPinBuf[10] = {0};
        char confirmPinBuf[10] = {0};

        char *tmp = getJSONString(body, "oldPin");
        if (tmp) strncpy(oldPinBuf, tmp, sizeof(oldPinBuf) - 1);
        tmp = getJSONString(body, "newPin");
        if (tmp) strncpy(newPinBuf, tmp, sizeof(newPinBuf) - 1);
        tmp = getJSONString(body, "confirmPin");
        if (tmp) strncpy(confirmPinBuf, tmp, sizeof(confirmPinBuf) - 1);

        Account *acc = findAccount(accNum);
        if (!acc) {
            sendJSON(client, 404, "{\"success\":false,\"message\":\"Account not found\"}");
            return;
        }
        if (strcmp(oldPinBuf, acc->pin) != 0) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"Invalid current PIN\"}");
            return;
        }
        if (strlen(newPinBuf) != 4 || strlen(confirmPinBuf) != 4) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"PIN must be 4 digits\"}");
            return;
        }
        if (strcmp(newPinBuf, confirmPinBuf) != 0) {
            sendJSON(client, 400, "{\"success\":false,\"message\":\"New PINs do not match\"}");
            return;
        }

        strncpy(acc->pin, newPinBuf, MAX_PIN - 1);
        acc->pin[MAX_PIN - 1] = '\0';
        saveAccount(*acc);

        sendJSON(client, 200, "{\"success\":true,\"message\":\"PIN changed successfully\"}");
        return;
    }

    // Get Transactions
    if (strncmp(uri, "/api/transactions/", 18) == 0 && strcmp(method, "GET") == 0) {
        int accNum = atoi(uri + 18);

        FILE *file = fopen("data/transactions.txt", "r");
        if (!file) {
            sendJSON(client, 200, "{\"transactions\":[]}");
            return;
        }

        char response[8192] = "{\"transactions\":[";
        int first = 1;
        int count = 0;
        char line[200];

        while (fgets(line, sizeof(line), file) && count < 50) {
            int txAccNum;
            char type[20];
            double amount, balance;
            char timestamp[30];

            if (sscanf(line, "%d,%19[^,],%lf,%lf,%29[^\n]",
                       &txAccNum, type, &amount, &balance, timestamp) == 5) {
                if (txAccNum == accNum) {
                    char txJSON[500];
                    if (!first) strcat(response, ",");
                    sprintf(txJSON,
                        "{\"type\":\"%s\",\"amount\":%.2f,\"balanceAfter\":%.2f,\"timestamp\":\"%s\"}",
                        type, amount, balance, timestamp);
                    strcat(response, txJSON);
                    first = 0;
                    count++;
                }
            }
        }

        strcat(response, "]}");
        fclose(file);
        sendJSON(client, 200, response);
        return;
    }

    sendJSON(client, 404, "{\"success\":false,\"message\":\"Endpoint not found\"}");
}

// Handle CORS preflight
void handleOPTIONS(SOCKET client) {
    char header[] =
        "HTTP/1.1 200 OK\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Length: 0\r\n"
        "Connection: close\r\n"
        "\r\n";
    send(client, header, strlen(header), 0);
}

// Handle client request
void handleClient(SOCKET client) {
    char buffer[BUFFER_SIZE];
    char method[16], uri[256], version[16];
    char body[BUFFER_SIZE];

    int n = recv(client, buffer, BUFFER_SIZE - 1, 0);
    if (n <= 0) {
        printf("DEBUG: recv returned %d\n", n);
        closesocket(client);
        return;
    }
    buffer[n] = '\0';
    printf("DEBUG: Received %d bytes: %.50s...\n", n, buffer);

    // Parse request line
    sscanf(buffer, "%15s %255s %15s", method, uri, version);
    printf("DEBUG: method=%s, uri=%s\n", method, uri);

    // Handle CORS preflight
    if (strcmp(method, "OPTIONS") == 0) {
        handleOPTIONS(client);
        closesocket(client);
        return;
    }

    // Extract body from the buffer we already received
    body[0] = '\0';
    if (strcmp(method, "POST") == 0) {
        char *bodyStart = strstr(buffer, "\r\n\r\n");
        if (bodyStart) {
            bodyStart += 4; // Skip \r\n\r\n
            strncpy(body, bodyStart, BUFFER_SIZE - 1);
            body[BUFFER_SIZE - 1] = '\0';
            printf("DEBUG: POST body = '%s'\n", body);
        }
    }

    // Route API requests
    if (strncmp(uri, "/api/", 5) == 0) {
        handleAPI(client, method, uri, body);
    } else {
        serveFile(client, uri);
    }

    closesocket(client);
}

int main() {
    WSADATA wsaData;
    SOCKET listenSocket, clientSocket;
    struct sockaddr_in serverAddr, clientAddr;
    int clientLen = sizeof(clientAddr);

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("Winsock init failed\n");
        return 1;
    }

    listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket == INVALID_SOCKET) {
        printf("Socket creation failed\n");
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(atoi(PORT));

    if (bind(listenSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        printf("Bind failed\n");
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    if (listen(listenSocket, 5) == SOCKET_ERROR) {
        printf("Listen failed\n");
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    loadAllAccounts();

    printf("========================================\n");
    printf("       SECURE BANK - ATM SYSTEM\n");
    printf("========================================\n");
    printf("  Web Server Running\n");
    printf("  Open: http://localhost:%s\n", PORT);
    printf("  Login Page: http://localhost:%s/index.html\n", PORT);
    printf("========================================\n");
    printf("  Press CTRL+C to stop the server\n");
    printf("========================================\n");

    while (1) {
        clientSocket = accept(listenSocket, (struct sockaddr *)&clientAddr, &clientLen);
        if (clientSocket == INVALID_SOCKET) {
            continue;
        }
        handleClient(clientSocket);
    }

    closesocket(listenSocket);
    WSACleanup();
    if (accounts) free(accounts);
    return 0;
}
