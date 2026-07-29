# ATM & Banking Management System (C++)

![C++](https://img.shields.io/badge/C%2B%2B-11-blue.svg) ![Paradigm](https://img.shields.io/badge/Paradigm-Procedural-orange.svg) ![Storage](https://img.shields.io/badge/Storage-Flat--File-green.svg)

Console-based ATM system in procedural C++ with persistent flat-file storage, audit logging, and loan management.
> University of Guilan — Computer Programming Course, 2026 | Amirreza Goleij

---

## Features
- **Admin:** Full customer CRUD, search, list
- **Banking:** Deposit, Withdraw, Transfer (atomic, dual-receipt)
- **Loans:** Application, 20% interest, installment repayment, closure detection
- **Security:** Hashed passwords, strict positive-value validation

---

## Data Files

| File | Purpose |
|------|---------|
| `customers.dat` | Accounts & hashed credentials |
| `loans.dat` | Loan records |
| `transactions.log` | Deposit / withdraw / repayment audit |
| `transfers.log` | Transfer history |
| `loan_transactions.log` | Loan events |

---

## Build & Run
```bash
g++ -std=c++11 -o atm main.cpp
./atm          # Linux/macOS
atm.exe        # Windows

---

## Changelog

| # | Bug | Fix |
|---|-----|-----|
| 1 | `customerMenu` bypassed audit logging | Routed through `deposit()` / `withdraw()` |
| 2 | `transfer()` unreachable from menu | Wired into customer menu |
| 3 | `getValidDouble` accepted zero | Tightened to `> 0` |
| 4 | `repayLoan()` missing `transactions.log` entry | Added audit entry on repayment |

---

## License
Educational use — free to use with attribution.
