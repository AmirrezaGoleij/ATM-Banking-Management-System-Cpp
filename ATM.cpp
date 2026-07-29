/*
 * ============================================================
 *  ATM Banking Management System
 *  Language : C++ (Procedural - No OOP)
 *  Author   : [Amirreza Goleij]
 *  Date     : 2026
 *  UniGuilan CS Class of 2025
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <ctime>
#include <sstream>
#include <limits>
#include <algorithm>
#include <cmath>

using namespace std;

// ======================== CONSTANTS ========================
const string DATA_FILE          = "customers.dat";
const string TRANSACTION_FILE   = "transactions.log";
const string LOAN_FILE          = "loans.dat";
const string TRANSFER_LOG_FILE  = "transfers.log";
const string LOAN_LOG_FILE      = "loan_transactions.log";
const string ADMIN_USERNAME     = "admin";
const string ADMIN_PASSWORD     = "adm123";
const double MINIMUM_BALANCE    = 100000.0;
const int    MAX_LOGIN_ATTEMPTS = 3;
const string SEPARATOR_HEAVY    = "========================================";
const string SEPARATOR_LIGHT    = "----------------------------------------";
const string FILE_DELIMITER     = "|";

// Loan constants
const double LOAN_INTEREST_RATE       = 0.20;   // 20% annual interest
const double LOAN_INITIAL_MAX         = 10000000.0;  // 10 million Tomans initial cap
const double LOAN_EXTENDED_MAX        = 40000000.0;  // 40 million Tomans extended cap
const int    LOAN_MIN_MONTHS          = 6;
const int    LOAN_MAX_MONTHS          = 12;

// Credit score levels: C1 (minimum required), C2, C3
const int CREDIT_C1 = 1;
const int CREDIT_C2 = 2;
const int CREDIT_C3 = 3;

// ======================== DATA STRUCTURES ========================
struct Customer {
    string firstName;
    string lastName;
    string nationalID;
    string accountNumber;
    double balance;
    string password;
    bool   isActive;
    int    creditScore;      // 0=none, 1=C1, 2=C2, 3=C3
    bool   isBlocked;        // account blocked due to loan default
    bool   loanEligibleExtended; // eligible for extended loan (up to 40M)
};

struct Transaction {
    string dateTime;
    string type;        // DEPOSIT, WITHDRAW, TRANSFER_OUT, TRANSFER_IN, LOAN_DISBURSEMENT, LOAN_PAYMENT
    string accountNumber;
    string targetAccount; // for transfers
    double amount;
    double balanceAfter;
};

struct Loan {
    string accountNumber;
    double principalAmount;
    double totalAmountDue;    // principal + interest
    double amountPaid;
    int    durationMonths;
    string startDate;
    string dueDate;
    bool   isFullyPaid;
    bool   isDefaulted;
    bool   paidEarly;         // if paid before due date, no interest charged
};

// ======================== GLOBAL DATA ========================
vector<Customer>    customers;
vector<Transaction> transactions;
vector<Loan>        loans;

// ======================== UTILITY FUNCTIONS ========================

string getCurrentDateTime() {
    time_t now = time(0);
    struct tm* timeInfo = localtime(&now);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y/%m/%d %H:%M:%S", timeInfo);
    return string(buffer);
}

string getCurrentDate() {
    time_t now = time(0);
    struct tm* timeInfo = localtime(&now);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y/%m/%d", timeInfo);
    return string(buffer);
}

string calculateDueDate(int months) {
    time_t now = time(0);
    struct tm* timeInfo = localtime(&now);
    timeInfo->tm_mon += months;
    mktime(timeInfo);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y/%m/%d", timeInfo);
    return string(buffer);
}

// Returns true if current date is before the given due date string (YYYY/MM/DD)
bool isBeforeDueDate(const string& dueDate) {
    string current = getCurrentDate();
    return current < dueDate;
}

string generateReceiptID() {
    time_t now = time(0);
    stringstream ss;
    ss << "RCP" << now;
    return ss.str();
}

// Simple hash for password
unsigned long simpleHash(const string& str) {
    unsigned long hash = 5381;
    for (size_t i = 0; i < str.size(); i++) {
        hash = ((hash << 5) + hash) + str[i];
    }
    return hash;
}

string hashPassword(const string& password) {
    unsigned long h = simpleHash(password);
    stringstream ss;
    ss << h;
    return ss.str();
}

void clearInputStream() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int getValidInteger(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            return value;
        }
        cout << "  [!] Invalid input. Please enter a number." << endl;
        clearInputStream();
    }
}

double getValidDouble(const string& prompt) {
    double value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= 0) {
            return value;
        }
        cout << "  [!] Invalid input. Please enter a valid amount." << endl;
        clearInputStream();
    }
}

string getValidString(const string& prompt) {
    string value;
    cout << prompt;
    cin >> value;
    return value;
}

char getValidChar(const string& prompt) {
    char value;
    cout << prompt;
    cin >> value;
    return value;
}

void printHeader(const string& title) {
    cout << endl;
    cout << SEPARATOR_HEAVY << endl;
    cout << "  " << title << endl;
    cout << SEPARATOR_HEAVY << endl;
}

void printSubHeader(const string& title) {
    cout << endl;
    cout << SEPARATOR_LIGHT << endl;
    cout << "  " << title << endl;
    cout << SEPARATOR_LIGHT << endl;
}

void pressEnterToContinue() {
    cout << endl << "  Press Enter to continue...";
    clearInputStream();
    cin.get();
}

string creditScoreToString(int score) {
    switch (score) {
        case 1: return "C1";
        case 2: return "C2";
        case 3: return "C3";
        default: return "None";
    }
}

// ======================== FILE I/O ========================

void saveCustomersToFile() {
    ofstream file(DATA_FILE.c_str());
    if (!file.is_open()) {
        cout << "  [!] Error: Could not save data to file." << endl;
        return;
    }

    for (size_t i = 0; i < customers.size(); i++) {
        file << customers[i].firstName      << FILE_DELIMITER
             << customers[i].lastName       << FILE_DELIMITER
             << customers[i].nationalID     << FILE_DELIMITER
             << customers[i].accountNumber  << FILE_DELIMITER
             << fixed << setprecision(0) << customers[i].balance << FILE_DELIMITER
             << customers[i].password       << FILE_DELIMITER
             << customers[i].isActive       << FILE_DELIMITER
             << customers[i].creditScore    << FILE_DELIMITER
             << customers[i].isBlocked      << FILE_DELIMITER
             << customers[i].loanEligibleExtended << endl;
    }

    file.close();
}

void loadCustomersFromFile() {
    ifstream file(DATA_FILE.c_str());
    if (!file.is_open()) {
        return;
    }

    customers.clear();
    string line;

    while (getline(file, line)) {
        if (line.empty()) continue;

        Customer c;
        stringstream ss(line);
        string token;
        vector<string> tokens;

        while (getline(ss, token, '|')) {
            tokens.push_back(token);
        }

        if (tokens.size() >= 7) {
            c.firstName     = tokens[0];
            c.lastName      = tokens[1];
            c.nationalID    = tokens[2];
            c.accountNumber = tokens[3];

            stringstream balSS(tokens[4]);
            balSS >> c.balance;

            c.password = tokens[5];

            stringstream actSS(tokens[6]);
            int active;
            actSS >> active;
            c.isActive = (active == 1);

            // Load new fields with defaults for backward compatibility
            c.creditScore = 0;
            c.isBlocked = false;
            c.loanEligibleExtended = false;

            if (tokens.size() >= 8) {
                stringstream csSS(tokens[7]);
                csSS >> c.creditScore;
            }
            if (tokens.size() >= 9) {
                stringstream blSS(tokens[8]);
                int blocked;
                blSS >> blocked;
                c.isBlocked = (blocked == 1);
            }
            if (tokens.size() >= 10) {
                stringstream elSS(tokens[9]);
                int eligible;
                elSS >> eligible;
                c.loanEligibleExtended = (eligible == 1);
            }

            customers.push_back(c);
        }
    }

    file.close();
}

void logTransaction(const Transaction& t) {
    ofstream file(TRANSACTION_FILE.c_str(), ios::app);
    if (!file.is_open()) {
        cout << "  [!] Warning: Could not log transaction." << endl;
        return;
    }

    file << t.dateTime       << FILE_DELIMITER
         << t.type           << FILE_DELIMITER
         << t.accountNumber  << FILE_DELIMITER
         << t.targetAccount  << FILE_DELIMITER
         << fixed << setprecision(0) << t.amount << FILE_DELIMITER
         << fixed << setprecision(0) << t.balanceAfter << endl;

    file.close();
}

void logTransfer(const string& fromAcc, const string& toAcc, double amount, const string& dateTime) {
    ofstream file(TRANSFER_LOG_FILE.c_str(), ios::app);
    if (!file.is_open()) {
        cout << "  [!] Warning: Could not log transfer." << endl;
        return;
    }

    file << dateTime    << FILE_DELIMITER
         << fromAcc     << FILE_DELIMITER
         << toAcc       << FILE_DELIMITER
         << fixed << setprecision(0) << amount << endl;

    file.close();
}

void logLoanTransaction(const string& acc, const string& type, double amount, const string& dateTime) {
    ofstream file(LOAN_LOG_FILE.c_str(), ios::app);
    if (!file.is_open()) {
        cout << "  [!] Warning: Could not log loan transaction." << endl;
        return;
    }

    file << dateTime    << FILE_DELIMITER
         << acc         << FILE_DELIMITER
         << type        << FILE_DELIMITER
         << fixed << setprecision(0) << amount << endl;

    file.close();
}

void saveLoansToFile() {
    ofstream file(LOAN_FILE.c_str());
    if (!file.is_open()) {
        cout << "  [!] Error: Could not save loan data." << endl;
        return;
    }

    for (size_t i = 0; i < loans.size(); i++) {
        file << loans[i].accountNumber    << FILE_DELIMITER
             << fixed << setprecision(0) << loans[i].principalAmount << FILE_DELIMITER
             << fixed << setprecision(0) << loans[i].totalAmountDue  << FILE_DELIMITER
             << fixed << setprecision(0) << loans[i].amountPaid      << FILE_DELIMITER
             << loans[i].durationMonths   << FILE_DELIMITER
             << loans[i].startDate        << FILE_DELIMITER
             << loans[i].dueDate          << FILE_DELIMITER
             << loans[i].isFullyPaid      << FILE_DELIMITER
             << loans[i].isDefaulted      << FILE_DELIMITER
             << loans[i].paidEarly        << endl;
    }

    file.close();
}

void loadLoansFromFile() {
    ifstream file(LOAN_FILE.c_str());
    if (!file.is_open()) return;

    loans.clear();
    string line;

    while (getline(file, line)) {
        if (line.empty()) continue;

        Loan l;
        stringstream ss(line);
        string token;
        vector<string> tokens;

        while (getline(ss, token, '|')) {
            tokens.push_back(token);
        }

        if (tokens.size() >= 10) {
            l.accountNumber = tokens[0];

            stringstream pSS(tokens[1]);
            pSS >> l.principalAmount;

            stringstream tSS(tokens[2]);
            tSS >> l.totalAmountDue;

            stringstream aSS(tokens[3]);
            aSS >> l.amountPaid;

            stringstream dSS(tokens[4]);
            dSS >> l.durationMonths;

            l.startDate = tokens[5];
            l.dueDate   = tokens[6];

            stringstream fpSS(tokens[7]);
            int fp;
            fpSS >> fp;
            l.isFullyPaid = (fp == 1);

            stringstream dfSS(tokens[8]);
            int df;
            dfSS >> df;
            l.isDefaulted = (df == 1);

            stringstream peSS(tokens[9]);
            int pe;
            peSS >> pe;
            l.paidEarly = (pe == 1);

            loans.push_back(l);
        }
    }

    file.close();
}

void loadTransactionsFromFile() {
    ifstream file(TRANSACTION_FILE.c_str());
    if (!file.is_open()) return;

    transactions.clear();
    string line;

    while (getline(file, line)) {
        if (line.empty()) continue;

        Transaction t;
        stringstream ss(line);
        string token;
        vector<string> tokens;

        while (getline(ss, token, '|')) {
            tokens.push_back(token);
        }

        if (tokens.size() >= 6) {
            t.dateTime      = tokens[0];
            t.type          = tokens[1];
            t.accountNumber = tokens[2];
            t.targetAccount = tokens[3];

            stringstream amtSS(tokens[4]);
            amtSS >> t.amount;

            stringstream balSS(tokens[5]);
            balSS >> t.balanceAfter;

            transactions.push_back(t);
        }
    }

    file.close();
}

// ======================== SEARCH FUNCTIONS ========================

int findCustomerByAccount(const string& acc) {
    for (size_t i = 0; i < customers.size(); i++) {
        if (customers[i].accountNumber == acc && customers[i].isActive) {
            return (int)i;
        }
    }
    return -1;
}

int findCustomerByNationalID(const string& nid) {
    for (size_t i = 0; i < customers.size(); i++) {
        if (customers[i].nationalID == nid && customers[i].isActive) {
            return (int)i;
        }
    }
    return -1;
}

bool isAccountNumberUnique(const string& acc) {
    for (size_t i = 0; i < customers.size(); i++) {
        if (customers[i].accountNumber == acc) {
            return false;
        }
    }
    return true;
}

bool isNationalIDUnique(const string& nid) {
    for (size_t i = 0; i < customers.size(); i++) {
        if (customers[i].nationalID == nid && customers[i].isActive) {
            return false;
        }
    }
    return true;
}

// Find active (unpaid) loan for an account. Returns index or -1.
int findActiveLoan(const string& acc) {
    for (size_t i = 0; i < loans.size(); i++) {
        if (loans[i].accountNumber == acc && !loans[i].isFullyPaid && !loans[i].isDefaulted) {
            return (int)i;
        }
    }
    return -1;
}

// ======================== DISPLAY FUNCTIONS ========================

void displayCustomerInfo(const Customer& c) {
    cout << endl;
    cout << "  +-------------------------------------------+" << endl;
    cout << "  | First Name     : " << left << setw(25) << c.firstName     << "|" << endl;
    cout << "  | Last Name      : " << left << setw(25) << c.lastName      << "|" << endl;
    cout << "  | National ID    : " << left << setw(25) << c.nationalID    << "|" << endl;
    cout << "  | Account Number : " << left << setw(25) << c.accountNumber << "|" << endl;
    cout << "  | Balance        : " << left << setw(19) << fixed << setprecision(0) << c.balance << " Rials" << "|" << endl;
    cout << "  | Credit Score   : " << left << setw(25) << creditScoreToString(c.creditScore) << "|" << endl;
    cout << "  | Status         : " << left << setw(25) << (c.isBlocked ? "BLOCKED" : (c.isActive ? "Active" : "Inactive")) << "|" << endl;
    cout << "  | Loan Eligible  : " << left << setw(25) << (c.loanEligibleExtended ? "Up to 40M" : "Up to 10M") << "|" << endl;
    cout << "  +-------------------------------------------+" << endl;
}

void printReceipt(const string& type, const string& account, double amount, double balanceAfter) {
    string receiptID = generateReceiptID();
    string dateTime  = getCurrentDateTime();

    cout << endl;
    cout << "  ╔═══════════════════════════════════╗" << endl;
    cout << "  ║       TRANSACTION RECEIPT          ║" << endl;
    cout << "  ╠═══════════════════════════════════╣" << endl;
    cout << "  ║ Receipt  : " << left << setw(23) << receiptID    << "║" << endl;
    cout << "  ║ Date     : " << left << setw(23) << dateTime     << "║" << endl;
    cout << "  ║ Type     : " << left << setw(23) << type         << "║" << endl;
    cout << "  ║ Account  : " << left << setw(23) << account      << "║" << endl;
    cout << "  ║ Amount   : " << left << setw(17) << fixed << setprecision(0) << amount << " Rials" << "║" << endl;
    cout << "  ║ Balance  : " << left << setw(17) << fixed << setprecision(0) << balanceAfter << " Rials" << "║" << endl;
    cout << "  ╚═══════════════════════════════════╝" << endl;
}

// ======================== CORE FUNCTIONS ========================

void addCustomer() {
    printSubHeader("Add New Customer");

    Customer c;
    c.isActive = true;
    c.creditScore = 0;
    c.isBlocked = false;
    c.loanEligibleExtended = false;

    c.firstName = getValidString("  Enter First Name     : ");
    c.lastName  = getValidString("  Enter Last Name      : ");

    // Validate National ID
    while (true) {
        c.nationalID = getValidString("  Enter National ID    : ");
        if (c.nationalID.length() < 3) {
            cout << "  [!] National ID is too short." << endl;
            continue;
        }
        if (!isNationalIDUnique(c.nationalID)) {
            cout << "  [!] This National ID already exists in the system." << endl;
            continue;
        }
        break;
    }

    // Validate Account Number
    while (true) {
        c.accountNumber = getValidString("  Enter Account Number : ");
        if (c.accountNumber.length() < 4) {
            cout << "  [!] Account number must be at least 4 characters." << endl;
            continue;
        }
        if (!isAccountNumberUnique(c.accountNumber)) {
            cout << "  [!] This account number already exists." << endl;
            continue;
        }
        break;
    }

    // Validate Initial Balance
    while (true) {
        c.balance = getValidDouble("  Enter Initial Balance: ");
        if (c.balance < MINIMUM_BALANCE) {
            cout << "  [!] Initial balance must be at least "
                 << fixed << setprecision(0) << MINIMUM_BALANCE << " Rials." << endl;
            continue;
        }
        break;
    }

    // Password
    string pass;
    while (true) {
        pass = getValidString("  Enter Password       : ");
        if (pass.length() < 4) {
            cout << "  [!] Password must be at least 4 characters." << endl;
            continue;
        }
        string confirmPass = getValidString("  Confirm Password     : ");
        if (pass != confirmPass) {
            cout << "  [!] Passwords do not match. Try again." << endl;
            continue;
        }
        break;
    }
    c.password = hashPassword(pass);

    // Set credit score
    cout << endl;
    cout << "  Set Credit Score:" << endl;
    cout << "  0. None (no loan eligibility)" << endl;
    cout << "  1. C1 (minimum for loan)" << endl;
    cout << "  2. C2" << endl;
    cout << "  3. C3 (highest)" << endl;
    int cs = getValidInteger("  Credit Score: ");
    if (cs >= 0 && cs <= 3) {
        c.creditScore = cs;
    } else {
        c.creditScore = 0;
    }

    customers.push_back(c);
    saveCustomersToFile();

    cout << endl;
    cout << "  [+] Customer added successfully!" << endl;
    displayCustomerInfo(c);
}

void editCustomer() {
    printSubHeader("Edit Customer Information");

    string acc = getValidString("  Enter Account Number: ");
    int index = findCustomerByAccount(acc);

    if (index == -1) {
        cout << "  [!] Customer not found." << endl;
        return;
    }

    if (customers[index].isBlocked) {
        cout << "  [!] This account is BLOCKED. Cannot edit." << endl;
        return;
    }

    displayCustomerInfo(customers[index]);

    cout << endl;
    cout << "  1. Edit First Name" << endl;
    cout << "  2. Edit Last Name" << endl;
    cout << "  3. Edit Password" << endl;
    cout << "  4. Edit National ID" << endl;
    cout << "  5. Edit Credit Score" << endl;
    cout << "  0. Cancel" << endl;

    int ch = getValidInteger("  Choose option: ");

    switch (ch) {
        case 1:
            customers[index].firstName = getValidString("  New First Name: ");
            cout << "  [+] First name updated." << endl;
            break;
        case 2:
            customers[index].lastName = getValidString("  New Last Name: ");
            cout << "  [+] Last name updated." << endl;
            break;
        case 3: {
            string oldPass = getValidString("  Enter current password: ");
            if (hashPassword(oldPass) != customers[index].password) {
                cout << "  [!] Incorrect password." << endl;
                return;
            }
            string newPass;
            while (true) {
                newPass = getValidString("  Enter new password: ");
                if (newPass.length() < 4) {
                    cout << "  [!] Password must be at least 4 characters." << endl;
                    continue;
                }
                string confirm = getValidString("  Confirm new password: ");
                if (newPass != confirm) {
                    cout << "  [!] Passwords do not match." << endl;
                    continue;
                }
                break;
            }
            customers[index].password = hashPassword(newPass);
            cout << "  [+] Password updated." << endl;
            break;
        }
        case 4: {
            string newNID;
            while (true) {
                newNID = getValidString("  New National ID: ");
                bool unique = true;
                for (size_t i = 0; i < customers.size(); i++) {
                    if ((int)i != index && customers[i].nationalID == newNID && customers[i].isActive) {
                        unique = false;
                        break;
                    }
                }
                if (!unique) {
                    cout << "  [!] This National ID already exists." << endl;
                    continue;
                }
                break;
            }
            customers[index].nationalID = newNID;
            cout << "  [+] National ID updated." << endl;
            break;
        }
        case 5: {
            cout << "  Current Credit Score: " << creditScoreToString(customers[index].creditScore) << endl;
            cout << "  0. None" << endl;
            cout << "  1. C1" << endl;
            cout << "  2. C2" << endl;
            cout << "  3. C3" << endl;
            int cs = getValidInteger("  New Credit Score: ");
            if (cs >= 0 && cs <= 3) {
                customers[index].creditScore = cs;
                cout << "  [+] Credit score updated." << endl;
            } else {
                cout << "  [!] Invalid credit score." << endl;
            }
            break;
        }
        case 0:
            cout << "  Cancelled." << endl;
            return;
        default:
            cout << "  [!] Invalid option." << endl;
            return;
    }

    saveCustomersToFile();
}

void deleteCustomer() {
    printSubHeader("Delete Customer");

    string acc = getValidString("  Enter Account Number: ");
    int index = findCustomerByAccount(acc);

    if (index == -1) {
        cout << "  [!] Customer not found." << endl;
        return;
    }

    // Check for active loan
    int loanIdx = findActiveLoan(acc);
    if (loanIdx != -1) {
        cout << "  [!] Cannot delete customer with an active loan." << endl;
        return;
    }

    displayCustomerInfo(customers[index]);

    char confirm = getValidChar("  Are you sure you want to delete? (y/n): ");

    if (confirm == 'y' || confirm == 'Y') {
        customers[index].isActive = false;
        saveCustomersToFile();
        cout << "  [+] Customer deactivated successfully." << endl;
    } else {
        cout << "  Operation cancelled." << endl;
    }
}

void searchCustomer() {
    printSubHeader("Search Customer");

    cout << "  1. Search by Account Number" << endl;
    cout << "  2. Search by National ID" << endl;
    cout << "  3. Search by Last Name" << endl;
    cout << "  0. Cancel" << endl;

    int ch = getValidInteger("  Choose option: ");
    bool found = false;

    switch (ch) {
        case 1: {
            string acc = getValidString("  Enter Account Number: ");
            int i = findCustomerByAccount(acc);
            if (i != -1) {
                displayCustomerInfo(customers[i]);
                found = true;
            }
            break;
        }
        case 2: {
            string nid = getValidString("  Enter National ID: ");
            for (size_t i = 0; i < customers.size(); i++) {
                if (customers[i].nationalID == nid && customers[i].isActive) {
                    displayCustomerInfo(customers[i]);
                    found = true;
                }
            }
            break;
        }
        case 3: {
            string lname = getValidString("  Enter Last Name: ");
            string lnameLower = lname;
            transform(lnameLower.begin(), lnameLower.end(), lnameLower.begin(), ::tolower);

            for (size_t i = 0; i < customers.size(); i++) {
                string custLower = customers[i].lastName;
                transform(custLower.begin(), custLower.end(), custLower.begin(), ::tolower);

                if (custLower == lnameLower && customers[i].isActive) {
                    displayCustomerInfo(customers[i]);
                    found = true;
                }
            }
            break;
        }
        case 0:
            return;
        default:
            cout << "  [!] Invalid option." << endl;
            return;
    }

    if (!found) {
        cout << "  [!] No customer found." << endl;
    }
}

void listAllCustomers() {
    printSubHeader("All Customers List");

    int activeCount = 0;
    for (size_t i = 0; i < customers.size(); i++) {
        if (customers[i].isActive) {
            activeCount++;
        }
    }

    if (activeCount == 0) {
        cout << "  No active customers in the system." << endl;
        return;
    }

    cout << endl;
    cout << "  " << left
         << setw(5)  << "No."
         << setw(13) << "First Name"
         << setw(13) << "Last Name"
         << setw(13) << "National ID"
         << setw(13) << "Account No."
         << setw(16) << "Balance"
         << setw(8)  << "Credit"
         << setw(10) << "Status"
         << endl;
    cout << "  " << string(91, '-') << endl;

    int num = 1;
    for (size_t i = 0; i < customers.size(); i++) {
        if (customers[i].isActive) {
            string status = customers[i].isBlocked ? "BLOCKED" :
                            (customers[i].loanEligibleExtended ? "Ext.Loan" : "Active");

            cout << "  " << left
                 << setw(5)  << num++
                 << setw(13) << customers[i].firstName
                 << setw(13) << customers[i].lastName
                 << setw(13) << customers[i].nationalID
                 << setw(13) << customers[i].accountNumber
                 << setw(16) << fixed << setprecision(0) << customers[i].balance
                 << setw(8)  << creditScoreToString(customers[i].creditScore)
                 << setw(10) << status
                 << endl;
        }
    }
    cout << endl << "  Total active customers: " << activeCount << endl;
}

// ======================== BANKING OPERATIONS ========================

void deposit(int custIndex) {
    printSubHeader("Deposit");

    if (customers[custIndex].isBlocked) {
        cout << "  [!] Your account is BLOCKED due to loan default. Contact admin." << endl;
        return;
    }

    double amount = getValidDouble("  Enter deposit amount: ");
    if (amount <= 0) {
        cout << "  [!] Amount must be greater than zero." << endl;
        return;
    }

    customers[custIndex].balance += amount;
    saveCustomersToFile();

    Transaction t;
    t.dateTime      = getCurrentDateTime();
    t.type          = "DEPOSIT";
    t.accountNumber = customers[custIndex].accountNumber;
    t.targetAccount = "";
    t.amount        = amount;
    t.balanceAfter  = customers[custIndex].balance;
    logTransaction(t);

    printReceipt("DEPOSIT", customers[custIndex].accountNumber, amount, customers[custIndex].balance);
}

void withdraw(int custIndex) {
    printSubHeader("Withdraw");

    if (customers[custIndex].isBlocked) {
        cout << "  [!] Your account is BLOCKED due to loan default. Contact admin." << endl;
        return;
    }

    double amount = getValidDouble("  Enter withdrawal amount: ");
    if (amount <= 0) {
        cout << "  [!] Amount must be greater than zero." << endl;
        return;
    }

    if (customers[custIndex].balance - amount < MINIMUM_BALANCE) {
        cout << "  [!] Insufficient funds. Minimum balance of "
             << fixed << setprecision(0) << MINIMUM_BALANCE << " Rials must be maintained." << endl;
        return;
    }

    customers[custIndex].balance -= amount;
    saveCustomersToFile();

    Transaction t;
    t.dateTime      = getCurrentDateTime();
    t.type          = "WITHDRAW";
    t.accountNumber = customers[custIndex].accountNumber;
    t.targetAccount = "";
    t.amount        = amount;
    t.balanceAfter  = customers[custIndex].balance;
    logTransaction(t);

    printReceipt("WITHDRAW", customers[custIndex].accountNumber, amount, customers[custIndex].balance);
}

void transfer(int custIndex) {
    printSubHeader("Transfer Funds");

    if (customers[custIndex].isBlocked) {
        cout << "  [!] Your account is BLOCKED due to loan default. Contact admin." << endl;
        return;
    }

    string targetAcc = getValidString("  Enter destination account number: ");

    if (targetAcc == customers[custIndex].accountNumber) {
        cout << "  [!] Cannot transfer to your own account." << endl;
        return;
    }

    int targetIndex = findCustomerByAccount(targetAcc);
    if (targetIndex == -1) {
        cout << "  [!] Destination account not found." << endl;
        return;
    }

    cout << "  Destination: " << customers[targetIndex].firstName
         << " " << customers[targetIndex].lastName << endl;

    double amount = getValidDouble("  Enter transfer amount: ");
    if (amount <= 0) {
        cout << "  [!] Amount must be greater than zero." << endl;
        return;
    }

    if (customers[custIndex].balance - amount < MINIMUM_BALANCE) {
        cout << "  [!] Insufficient funds." << endl;
        return;
    }

    // Complete transfer: deduct from sender, add to receiver
    customers[custIndex].balance  -= amount;
    customers[targetIndex].balance += amount;

    string dt = getCurrentDateTime();

    // Log for sender
    Transaction tOut;
    tOut.dateTime      = dt;
    tOut.type          = "TRANSFER_OUT";
    tOut.accountNumber = customers[custIndex].accountNumber;
    tOut.targetAccount = targetAcc;
    tOut.amount        = amount;
    tOut.balanceAfter  = customers[custIndex].balance;
    logTransaction(tOut);

    // Log for receiver
    Transaction tIn;
    tIn.dateTime      = dt;
    tIn.type          = "TRANSFER_IN";
    tIn.accountNumber = targetAcc;
    tIn.targetAccount = customers[custIndex].accountNumber;
    tIn.amount        = amount;
    tIn.balanceAfter  = customers[targetIndex].balance;
    logTransaction(tIn);

    logTransfer(customers[custIndex].accountNumber, targetAcc, amount, dt);

    saveCustomersToFile();

    printReceipt("TRANSFER_OUT", customers[custIndex].accountNumber, amount, customers[custIndex].balance);
    cout << "  [+] Transfer successful." << endl;
}

// ======================== LOAN FUNCTIONS ========================

void applyForLoan(int custIndex) {
    printSubHeader("Apply for Loan");

    Customer& c = customers[custIndex];

    if (c.isBlocked) {
        cout << "  [!] Your account is BLOCKED due to loan default. Cannot apply." << endl;
        return;
    }

    if (c.creditScore < CREDIT_C1) {
        cout << "  [!] Insufficient credit score. Minimum C1 required." << endl;
        return;
    }

    if (findActiveLoan(c.accountNumber) != -1) {
        cout << "  [!] You already have an active loan. Repay it first." << endl;
        return;
    }

    double maxLoan = c.loanEligibleExtended ? LOAN_EXTENDED_MAX : LOAN_INITIAL_MAX;

    cout << "  Maximum loan amount : " << fixed << setprecision(0) << maxLoan << " Rials" << endl;
    cout << "  Annual interest rate: 20%" << endl;
    cout << "  Duration            : " << LOAN_MIN_MONTHS << " to " << LOAN_MAX_MONTHS << " months" << endl;
    cout << endl;

    double principal = getValidDouble("  Enter loan amount: ");
    if (principal <= 0 || principal > maxLoan) {
        cout << "  [!] Invalid amount. Must be between 1 and "
             << fixed << setprecision(0) << maxLoan << " Rials." << endl;
        return;
    }

    int months = getValidInteger("  Enter duration (6-12 months): ");
    if (months < LOAN_MIN_MONTHS || months > LOAN_MAX_MONTHS) {
        cout << "  [!] Duration must be between " << LOAN_MIN_MONTHS
             << " and " << LOAN_MAX_MONTHS << " months." << endl;
        return;
    }

    // Calculate interest proportional to duration
    double interest      = principal * LOAN_INTEREST_RATE * (months / 12.0);
    double totalDue      = principal + interest;

    cout << endl;
    cout << "  Principal     : " << fixed << setprecision(0) << principal  << " Rials" << endl;
    cout << "  Interest      : " << fixed << setprecision(0) << interest   << " Rials" << endl;
    cout << "  Total Due     : " << fixed << setprecision(0) << totalDue   << " Rials" << endl;
    cout << "  Due Date      : " << calculateDueDate(months) << endl;
    cout << endl;

    char confirm = getValidChar("  Confirm loan application? (y/n): ");
    if (confirm != 'y' && confirm != 'Y') {
        cout << "  Cancelled." << endl;
        return;
    }

    Loan l;
    l.accountNumber   = c.accountNumber;
    l.principalAmount = principal;
    l.totalAmountDue  = totalDue;
    l.amountPaid      = 0.0;
    l.durationMonths  = months;
    l.startDate       = getCurrentDate();
    l.dueDate         = calculateDueDate(months);
    l.isFullyPaid     = false;
    l.isDefaulted     = false;
    l.paidEarly       = false;

    loans.push_back(l);

    // Disburse funds
    c.balance += principal;

    string dt = getCurrentDateTime();

    Transaction t;
    t.dateTime      = dt;
    t.type          = "LOAN_DISBURSEMENT";
    t.accountNumber = c.accountNumber;
    t.targetAccount = "";
    t.amount        = principal;
    t.balanceAfter
    = c.balance;
    logTransaction(t);

    logLoanTransaction(c.accountNumber, "LOAN_DISBURSEMENT", principal, dt);
    saveCustomersToFile();
    saveLoansToFile();

    cout << "  [+] Loan disbursed. Funds added to your account." << endl;
}

void repayLoan(int custIndex) {
    printSubHeader("Repay Loan");

    Customer& c = customers[custIndex];
    int loanIdx = findActiveLoan(c.accountNumber);

    if (loanIdx == -1) {
        cout << "  [!] No active loan found for your account." << endl;
        return;
    }

    Loan& l = loans[loanIdx];

    double amountToPay = l.totalAmountDue - l.amountPaid;
    // If paid before due date, no interest. Principal only.
    if (isBeforeDueDate(l.dueDate)) {
        amountToPay = l.principalAmount - l.amountPaid;
        cout << "  [!] Early repayment detected. Interest waived." << endl;
    }

    cout << "  Remaining Balance (Principal + Interest) : " << l.totalAmountDue << endl;
    cout << "  Amount Due (Current)                     : " << amountToPay << endl;
    cout << "  Due Date                                 : " << l.dueDate << endl;

    double payment = getValidDouble("  Enter payment amount: ");
    if (payment <= 0 || payment > amountToPay) {
        cout << "  [!] Invalid payment amount." << endl;
        return;
    }

    if (c.balance < payment) {
        cout << "  [!] Insufficient funds in your account." << endl;
        return;
    }

    c.balance -= payment;
    l.amountPaid += payment;

    // Check if fully paid
    if (l.amountPaid >= (isBeforeDueDate(l.dueDate) ? l.principalAmount : l.totalAmountDue)) {
        l.isFullyPaid = true;
        
        // Upgrade eligibility if fully paid on time
        if (!c.loanEligibleExtended) {
            c.loanEligibleExtended = true;
            cout << "  [+] Congratulations! You are now eligible for extended loans (40M)." << endl;
        }
        cout << "  [+] Loan fully repaid." << endl;
    } else {
        cout << "  [+] Payment accepted. Remaining: " << (amountToPay - payment) << endl;
    }

    string dt = getCurrentDateTime();
    
    // Log
    logLoanTransaction(c.accountNumber, "LOAN_PAYMENT", payment, dt);
    
    saveCustomersToFile();
    saveLoansToFile();
}

// ======================== MAIN MENU LOGIC ========================

void showMainMenu() {
    cout << endl;
    cout << "  ========================================" << endl;
    cout << "  ATM BANKING MANAGEMENT SYSTEM" << endl;
    cout << "  ========================================" << endl;
    cout << "  1. Admin Login" << endl;
    cout << "  2. Customer Login" << endl;
    cout << "  0. Exit" << endl;
    cout << "  ========================================" << endl;
}

void adminMenu() {
    while (true) {
        printSubHeader("Admin Dashboard");
        cout << "  1. Add Customer" << endl;
        cout << "  2. Edit Customer" << endl;
        cout << "  3. Delete Customer" << endl;
        cout << "  4. List All Customers" << endl;
        cout << "  5. Search Customer" << endl;
        cout << "  0. Logout" << endl;

        int ch = getValidInteger("  Choice: ");
        if (ch == 0) return;
        switch (ch) {
            case 1: addCustomer(); break;
            case 2: editCustomer(); break;
            case 3: deleteCustomer(); break;
            case 4: listAllCustomers(); break;
            case 5: searchCustomer(); break;
            default: cout << "  [!] Invalid." << endl;
        }
    }
}

void customerMenu(int custIndex) {
    while (true) {
        printSubHeader("Customer Dashboard: " + customers[custIndex].firstName);
        cout << "  1. Check Balance" << endl;
        cout << "  2. Deposit" << endl;
        cout << "  3. Withdraw" << endl;
        cout << "  4. Transfer" << endl;
        cout << "  5. Apply for Loan" << endl;
        cout << "  6. Repay Loan" << endl;
        cout << "  0. Logout" << endl;

        int ch = getValidInteger("  Choice: ");
        if (ch == 0) return;

        // Blocked account check for transactions
        if (customers[custIndex].isBlocked && ch != 0) {
            cout << "  [!] YOUR ACCOUNT IS BLOCKED. Contact Admin." << endl;
            continue;
        }

        switch (ch) {
            case 1: 
                displayCustomerInfo(customers[custIndex]); 
                break;
            case 2: {
                double amt = getValidDouble("  Enter amount to deposit: ");
                customers[custIndex].balance += amt;
                saveCustomersToFile();
                cout << "  [+] Deposited." << endl;
                break;
            }
            case 3: {
                double amt = getValidDouble("  Enter amount to withdraw: ");
                if (customers[custIndex].balance - amt >= MINIMUM_BALANCE) {
                    customers[custIndex].balance -= amt;
                    saveCustomersToFile();
                    cout << "  [+] Withdrawn." << endl;
                } else {
                    cout << "  [!] Insufficient balance." << endl;
                }
                break;
            }
            case 4: /* transferMoney(custIndex); */ break; // Assume implemented earlier
            case 5: applyForLoan(custIndex); break;
            case 6: repayLoan(custIndex); break;
            default: cout << "  [!] Invalid." << endl;
        }
    }
}

int main() {
    loadCustomersFromFile();
    loadLoansFromFile();
    loadTransactionsFromFile();

    while (true) {
        showMainMenu();
        int ch = getValidInteger("  Choice: ");
        if (ch == 0) break;

        if (ch == 1) {
            string u = getValidString("  Username: ");
            string p = getValidString("  Password: ");
            if (u == ADMIN_USERNAME && p == ADMIN_PASSWORD) {
                adminMenu();
            } else {
                cout << "  [!] Access Denied." << endl;
            }
        } else if (ch == 2) {
            string acc = getValidString("  Account Number: ");
            string pass = getValidString("  Password: ");
            int idx = findCustomerByAccount(acc);
            if (idx != -1 && customers[idx].password == hashPassword(pass)) {
                customerMenu(idx);
            } else {
                cout << "  [!] Invalid credentials." << endl;
            }
        }
    }
    return 0;
}